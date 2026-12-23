#include "MotionModule.h"
#include "Memory/ObjectMemory.h"
#include "Services/Modules/ModuleService.h"

DEFINE_LOG(MotionModule);

std::array<Modules::PinMode, Modules::BusPins::IOCount> MotionModule::PinModes(const Config& config){
	std::array<Modules::PinMode, Modules::BusPins::IOCount> modes = {};
	modes[config.sensePin] = Modules::PinMode::Input;

	for(uint8_t led = 0; led < config.ledCount && led < MaxLEDCount; led++){
		modes[config.ledPins[led]] = Modules::PinMode::Output;
	}

	return modes;
}

MotionModule::MotionModule(const Modules::BusPins& busPins, const Config& config) : Super(ModuleType, busPins), config(config){
	pin = static_cast<gpio_num_t>(busPins.subAddressPins[config.sensePin].inputPort);
	active = gpio_get_level(pin);

	sem = xSemaphoreCreateBinary();
	thread = std::make_unique<Threaded>([this]() {
		if(!debouncing){
			if(xSemaphoreTake(sem, pdMS_TO_TICKS(IdleWaitMs)) != pdTRUE){
				return; // periodic wake so a pending stop() can join
			}
			debouncing = true;
			return;
		}

		if(xSemaphoreTake(sem, pdMS_TO_TICKS(DebounceMs)) == pdTRUE){
			CMF_LOG(MotionModule, Debug, "ignored bounce");
			return;
		}

		debouncing = false;
		bool newActive = gpio_get_level(pin);
		if(newActive == active.load()) return;

		active = newActive;

		ModuleService* parent = cast<ModuleService>(getOwner());
		if(parent == nullptr){
			CMF_LOG(MotionModule, Error, "Parent isn't ModuleService!");
			return;
		}

		parent->OnMotion.broadcast(active.load());
	}, "MotionModule", 0, 3 * 1024, CONFIG_CMF_THREADED_PRIORITY, CONFIG_CMF_THREADED_CPU_CORE, false);


	const gpio_config_t io_conf = {
		.pin_bit_mask = 1ULL << pin,
		.mode = GPIO_MODE_INPUT,
		.pull_up_en = GPIO_PULLUP_DISABLE,
		.pull_down_en = GPIO_PULLDOWN_ENABLE,
		.intr_type = GPIO_INTR_ANYEDGE
	};

	gpio_config(&io_conf);
	gpio_isr_handler_add(pin, isr, this);
	gpio_intr_enable(pin);

	setLEDs(false);

	thread->start();
}

MotionModule::~MotionModule() noexcept{
	gpio_intr_disable(pin);
	gpio_isr_handler_remove(pin);

	thread->stop();
	vSemaphoreDelete(sem);
}

void MotionModule::setLEDs(bool state){
	for(uint8_t led = 0; led < config.ledCount; led++){
		setLED(led, state);
	}
}

void MotionModule::setLED(uint8_t led, bool state){
	if(led >= config.ledCount || led >= MaxLEDCount){
		return;
	}

	const Modules::IOPin& ioPin = pins.subAddressPins[config.ledPins[led]];
	if(ioPin.outputDriver){
		ioPin.outputDriver->write(ioPin.outputPort, state);
	}
}

bool MotionModule::getState() const{
	return active;
}

void IRAM_ATTR MotionModule::isr(void* arg){
	if(arg == nullptr){
		return;
	}

	MotionModule* motion = static_cast<MotionModule*>(arg);
	BaseType_t higherPrioTask = pdFALSE;
	xSemaphoreGiveFromISR(motion->sem, &higherPrioTask);
	portYIELD_FROM_ISR(higherPrioTask);
}
