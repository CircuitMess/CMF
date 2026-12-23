#ifndef CMF_ACCELEROMETERMODULE_H
#define CMF_ACCELEROMETERMODULE_H

#include "Object/Class.h"
#include "Services/Modules/ModuleDevice.h"
#include "Periphery/I2CDevice.h"
#include <memory>
#include <array>

class AccelerometerModule : public ModuleDevice {
	GENERATED_BODY(AccelerometerModule, ModuleDevice, CONSTRUCTOR_PACK(const Modules::BusPins&))

public:
	struct Sample {
		float x;
		float y;
		float z;
	};

	struct Config {
		uint8_t i2cAddress;
	};

	static constexpr Modules::Type ModuleType = Modules::Type::Accelerometer;

	static std::array<Modules::PinMode, Modules::BusPins::IOCount> PinModes(const Config& config);

	AccelerometerModule(const Modules::BusPins& busPins = {}, const Config& config = {});

	bool isReady() const;

	bool read(Sample& out);

private:
	static constexpr uint8_t RegWhoAmI = 0x0F;
	static constexpr uint8_t RegCtrl1 = 0x20;
	static constexpr uint8_t RegCtrl4 = 0x23;
	static constexpr uint8_t RegOutXL = 0x28;

	static constexpr uint8_t ValWhoAmI = 0x11;
	static constexpr uint8_t ValCtrl1 = 0x57;
	static constexpr uint8_t ValCtrl4 = 0x88;

	static constexpr uint8_t AutoIncrement = 0x80;
	static constexpr size_t SampleSize = 6;
	static constexpr float CountsPerG = 1000.0f;

	std::unique_ptr<I2CDevice> dev;
	bool ready = false;
};


#endif //CMF_ACCELEROMETERMODULE_H
