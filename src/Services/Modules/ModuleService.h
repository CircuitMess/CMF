#ifndef CMF_MODULESERVICE_H
#define CMF_MODULESERVICE_H

#include <array>
#include <set>
#include <vector>
#include "Entity/AsyncEntity.h"
#include "Log/Log.h"
#include "ModuleType.h"
#include "Event/EventBroadcaster.h"
#include "Drivers/Interface/InputDriver.h"
#include "Drivers/Interface/OutputDriver.h"
#include "ModuleDevice.h"
#include "ModuleDefs.h"
#include "Event/EventDelegate.h"
#include "Util/stdafx.h"

DEFINE_LOG(ModuleService)

/**
* Service for managing UMAX modules (https://www.lcsc.com/datasheet/C404108.pdf)
 *
 * Its job is to detect and manage instances of plugged-in modules.
 * Number of buses is set via CONFIG_CMF_MODULESERVICE_NUM_BUSES (KConfig, range 1–16, default 1).
*/


class ModuleService : public AsyncEntity {
	GENERATED_BODY(ModuleService, AsyncEntity, CONSTRUCTOR_PACK(std::array<Modules::BusPins, CONFIG_CMF_MODULESERVICE_NUM_BUSES>, std::vector<Modules::Definition>));
public:

	enum class Action : uint8_t {
		Insert, Remove
	};

#if CONFIG_CMF_MODULESERVICE_NUM_BUSES == 1
	ModuleService(const Modules::BusPins& busPins, std::vector<Modules::Definition> definitions, bool internalStack = true) : ModuleService(std::array{ busPins }, std::move(definitions), internalStack){}
#endif

	ModuleService(std::array<Modules::BusPins, CONFIG_CMF_MODULESERVICE_NUM_BUSES> busPins, std::vector<Modules::Definition> definitions, bool internalStack = true) :
			Super(CONFIG_CMF_MODULESERVICE_TICK_INTERVAL / portTICK_PERIOD_MS, CONFIG_CMF_MODULESERVICE_STACK_SIZE, CONFIG_CMF_MODULESERVICE_THREAD_PRIORITY, CONFIG_CMF_MODULESERVICE_CPU_CORE, internalStack), busPins(std::move(busPins)), definitions(std::move(definitions)){
		populateInputDrivers();
		populateDetectPins();

		for(uint8_t i = 0; i < CONFIG_CMF_MODULESERVICE_NUM_BUSES; i++){
			registerSubAddressPinsInput(i);
		}
	}

	/**
	 * uint8_t - busID
	 * Type - type of module
	 * Action - Insert or Remove
	 */
	DECLARE_EVENT(ModulesEvent, ModuleService, uint8_t, Modules::Type, Action)
	ModulesEvent ModulesEvent{ this };

	StrongObjectPtr<ModuleDevice> getDevice(uint8_t bus = 0){
		if(bus >= CONFIG_CMF_MODULESERVICE_NUM_BUSES) return nullptr;

		return busContexts[bus].instance;
	}

	Modules::Type getInserted(uint8_t bus = 0){
		if(bus >= CONFIG_CMF_MODULESERVICE_NUM_BUSES) return Modules::Type::Unknown;

		if(!busContexts[bus].inserted){
			return Modules::Type::Unknown;
		}

		return busContexts[bus].type;
	}


#ifdef CONFIG_CMF_MODULE_MOTION
	/**
	 * bool state - true = motion started, false = motion stopped
	 */
	DECLARE_DELEGATE(MotionEvent, bool);
	MotionEvent OnMotion;
#endif

private:
	static constexpr uint32_t InsertSettleMs = 100;

	const std::array<Modules::BusPins, CONFIG_CMF_MODULESERVICE_NUM_BUSES> busPins;
	const std::vector<Modules::Definition> definitions;
	std::array<bool, Modules::BusPins::IOCount> detectPins = {};

	struct BusContext {
		bool inserted;
		Modules::Type type;
		StrongObjectPtr<ModuleDevice> instance;
	} busContexts[CONFIG_CMF_MODULESERVICE_NUM_BUSES];


	void tick(float deltaTime) noexcept override{
		Super::tick(deltaTime);

		scanAllInputs();

		for(uint8_t i = 0; i < CONFIG_CMF_MODULESERVICE_NUM_BUSES; i++){
			loopCheck(i);
		}
	}

	void loopCheck(uint8_t bus){
		const bool nowInserted = checkInserted(bus);
		if(busContexts[bus].inserted && !nowInserted){
			busContexts[bus].inserted = false;
			const auto removed = busContexts[bus].type;

			busContexts[bus].type = Modules::Type::Unknown;

			CMF_LOG(ModuleService, LogLevel::Info, "Module %d removed from bus %d", (int) removed, bus);
			ModulesEvent.broadcast(bus, removed, Action::Remove);

			if(busContexts[bus].instance.isValid()){
				delete *busContexts[bus].instance;
			}
			busContexts[bus].instance = nullptr;

			registerSubAddressPinsInput(bus);
		}else if(!busContexts[bus].inserted && nowInserted){
			delayMillis(InsertSettleMs);
			scanAllInputs();
			const Modules::Definition* first = checkAddr(bus);

			delayMillis(InsertSettleMs);
			scanAllInputs();
			const Modules::Definition* definition = checkAddr(bus);

			if(!checkInserted(bus) || definition != first){
				return;
			}

			const Modules::Type type = definition != nullptr ? definition->type : Modules::Type::Unknown;

			busContexts[bus].type = type;
			busContexts[bus].inserted = true;

			CMF_LOG(ModuleService, LogLevel::Info, "Module %d inserted into bus %d", (int) type, bus);
			ModulesEvent.broadcast(bus, type, Action::Insert);

			if(definition != nullptr){
				registerSubAddressPinsModule(bus, *definition);

				if(definition->create){
					busContexts[bus].instance = definition->create(this, busPins[bus]);
				}
			}
		}
	}

	bool checkInserted(uint8_t bus){
		//TODO - make DET pin reading interrupt driven instead of polling

		const auto pin1 = busPins[bus].detPins[0];
		const auto pin2 = busPins[bus].detPins[1];

		const bool det1 = pin1.driver->read(pin1.port);
		const bool det2 = pin2.driver->read(pin2.port);

		CMF_LOG(ModuleService, Debug, "det1: %d, det2: %d", det1, det2);
		return det1 == 0 && det2 == 1;
	}

	/**
	 * Reads the main address and returns the matching row of the firmware's module table.
	 * Returns nullptr if no row matches (unknown module).
	 */
	const Modules::Definition* checkAddr(uint8_t bus){
		uint8_t addr = 0;
		for(uint8_t i = 0; i < 6; i++){
			const InputPin pin = busPins[bus].addr[i];

			if(pin.driver->read(pin.port) > 0.0f){
				addr |= 1 << i;
			}
		}

		CMF_LOG(ModuleService, LogLevel::Info, "primary address %d", addr);

		for(const Modules::Definition& definition : definitions){
			if(definition.mainAddress != addr){
				continue;
			}

			if(matchSubAddress(bus, definition.subAddress)){
				return &definition;
			}
		}

		CMF_LOG(ModuleService, LogLevel::Warning, "Unknown main-sub address combination");
		return nullptr;
	}

	bool matchSubAddress(uint8_t bus, const Modules::SubAddress& subAddress){
		switch(subAddress.type){
			case Modules::SubAddress::Type::None: {
				return true;
			}
			case Modules::SubAddress::Type::Pins: {
				uint8_t value = 0;
				for(uint8_t i = 0; i < subAddress.pinCount; i++){
					const uint8_t index = static_cast<uint8_t>(subAddress.firstPin + i);
					if(index >= Modules::BusPins::IOCount){
						return false;
					}

					const Modules::IOPin& pin = busPins[bus].subAddressPins[index];
					if(pin.inputDriver == nullptr){
						return false;
					}

					if(pin.inputDriver->read(pin.inputPort) > 0.0f){
						value |= 1 << i;
					}
				}

				return value == subAddress.pinValue;
			}
			case Modules::SubAddress::Type::I2C: {
				if(busPins[bus].i2c == nullptr){
					return false;
				}

				return busPins[bus].i2c->probe(subAddress.i2cAddress) == ESP_OK;
			}
			default: {
				return false;
			}
		}
	}

	//Set of inputDrivers prevents unnecessary polling of the same InputDriver multiple times.
	std::set<InputDriver*> inputDriverSet;

	/**
	 * Populates the inputDriverSets with their respective inputDrivers
	 */
	void populateInputDrivers(){
		for(uint8_t bus = 0; bus < CONFIG_CMF_MODULESERVICE_NUM_BUSES; ++bus){
			auto& pins = busPins[bus];

			// Address pins
			for(const auto& pin : pins.addr){
				if(pin.driver) inputDriverSet.insert(pin.driver);
			}
			// Detection pins
			for(const auto& pin : pins.detPins){
				if(pin.driver) inputDriverSet.insert(pin.driver);
			}
			// SubAddress pins
			for(const auto& ioPin : pins.subAddressPins){
				if(ioPin.inputDriver) inputDriverSet.insert(ioPin.inputDriver);
			}
		}
	}

	/**
	 * Calls scan on every InputDriver across all registered buses.
	 */
	void scanAllInputs() const {
		for(InputDriver* driver : inputDriverSet){
			driver->scan();
		}
	}

	void populateDetectPins(){
		for(const Modules::Definition& definition : definitions){
			const Modules::SubAddress& subAddress = definition.subAddress;
			if(subAddress.type != Modules::SubAddress::Type::Pins){
				continue;
			}

			for(uint8_t i = 0; i < subAddress.pinCount; i++){
				const uint8_t index = static_cast<uint8_t>(subAddress.firstPin + i);
				if(index < Modules::BusPins::IOCount){
					detectPins[index] = true;
				}
			}
		}
	}

	void registerSubAddressPinsInput(uint8_t bus){
		for(uint8_t i = 0; i < Modules::BusPins::IOCount; i++){
			if(!detectPins[i]){
				continue;
			}

			const Modules::IOPin& pin = busPins[bus].subAddressPins[i];
			if(pin.inputDriver != nullptr){
				pin.inputDriver->registerInput({ pin.inputPort });
			}
		}
	}

	void registerSubAddressPinsModule(uint8_t bus, const Modules::Definition& definition){
		for(uint8_t i = 0; i < Modules::BusPins::IOCount; i++){
			const Modules::IOPin& pin = busPins[bus].subAddressPins[i];
			if(definition.pinModes[i] == Modules::PinMode::Input && pin.inputDriver != nullptr){
				pin.inputDriver->registerInput({ pin.inputPort });
			}else if(definition.pinModes[i] == Modules::PinMode::Output && pin.outputDriver != nullptr){
				pin.outputDriver->registerOutput({ pin.outputPort });
			}
		}
	}
};


#endif //CMF_MODULESERVICE_H
