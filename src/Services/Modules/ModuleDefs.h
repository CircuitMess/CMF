#ifndef CMF_MODULEDEFS_H
#define CMF_MODULEDEFS_H

#include "ModuleType.h"
#include "ModuleDevice.h"
#include "Memory/ObjectMemory.h"
#include <array>
#include <functional>

namespace Modules {

/**
 * Tells apart modules that share a main address, either by reading IO pins or by probing an I2C address.
 * IO pins are counted from 0 (0 is IO_1, 5 is IO_6).
 */
struct SubAddress {
	enum class Type : uint8_t {
		None, Pins, I2C
	};

	Type type = Type::None;
	uint8_t firstPin = 0;
	uint8_t pinCount = 0;
	uint8_t pinValue = 0;
	uint8_t i2cAddress = 0;

	static constexpr SubAddress Pins(uint8_t firstPin, uint8_t pinCount, uint8_t pinValue){
		return SubAddress{ .type = Type::Pins, .firstPin = firstPin, .pinCount = pinCount, .pinValue = pinValue };
	}

	static constexpr SubAddress I2C(uint8_t i2cAddress){
		return SubAddress{ .type = Type::I2C, .i2cAddress = i2cAddress };
	}
};

/**
 * One row of the module table a firmware passes to ModuleService. CMF holds no list of modules itself.
 *
 *     Modules::Definition::define<LEDModule>(21, Modules::SubAddress::Pins(2, 3, 1), { .ledPin = 0 })
 *
 * reads: main address 21, with IO pins 2..4 reading 1, is an LEDModule whose LED is on IO pin 0.
 */
struct Definition {
	uint8_t mainAddress = 0;
	SubAddress subAddress = {};
	Type type = Type::Unknown;
	std::array<PinMode, BusPins::IOCount> pinModes = {};
	std::function<StrongObjectPtr<ModuleDevice>(Object*, const BusPins&)> create;

	/**
	 * Makes a row for module class T. The type and pin modes are taken from the class itself.
	 */
	template<typename T>
	static Definition define(uint8_t mainAddress, const SubAddress& subAddress, const typename T::Config& config){
		return Definition{
			.mainAddress = mainAddress,
			.subAddress = subAddress,
			.type = T::ModuleType,
			.pinModes = T::PinModes(config),
			.create = [config](Object* owner, const BusPins& busPins) -> StrongObjectPtr<ModuleDevice> {
				return newObject<T>(owner, busPins, config);
			}
		};
	}
};

}

#endif //CMF_MODULEDEFS_H
