#include "AccelerometerModule.h"
#include "Periphery/I2CMaster.h"
#include "Log/Log.h"

DEFINE_LOG(AccelerometerModule);

std::array<Modules::PinMode, Modules::BusPins::IOCount> AccelerometerModule::PinModes(const Config& config){
	return {};
}

AccelerometerModule::AccelerometerModule(const Modules::BusPins& busPins, const Config& config) : Super(ModuleType, busPins){
	if(busPins.i2c == nullptr){
		return;
	}

	dev = busPins.i2c->addDevice(config.i2cAddress);
	if(!dev){
		CMF_LOG(AccelerometerModule, LogLevel::Error, "I2C device is null");
		return;
	}

	uint8_t id = 0;
	if(dev->readRegister(RegWhoAmI, id) != ESP_OK){
		CMF_LOG(AccelerometerModule, LogLevel::Error, "Transmission error");
		return;
	}

	if(id != ValWhoAmI){
		CMF_LOG(AccelerometerModule, LogLevel::Error, "ID mismatch: expected %d, got %d", ValWhoAmI, id);
		return;
	}

	if(dev->writeRegister(RegCtrl1, ValCtrl1) != ESP_OK){
		return;
	}

	if(dev->writeRegister(RegCtrl4, ValCtrl4) != ESP_OK){
		return;
	}

	ready = true;
}

bool AccelerometerModule::isReady() const{
	return ready;
}

bool AccelerometerModule::read(Sample& out){
	if(!ready){
		return false;
	}

	uint8_t buf[SampleSize];
	if(dev->readRegister(static_cast<uint8_t>(RegOutXL | AutoIncrement), buf, SampleSize) != ESP_OK){
		return false;
	}

	const int16_t rawX = static_cast<int16_t>((static_cast<uint16_t>(buf[1]) << 8) | buf[0]);
	const int16_t rawY = static_cast<int16_t>((static_cast<uint16_t>(buf[3]) << 8) | buf[2]);
	const int16_t rawZ = static_cast<int16_t>((static_cast<uint16_t>(buf[5]) << 8) | buf[4]);

	out.x = static_cast<float>(rawX >> 4) / CountsPerG;
	out.y = static_cast<float>(rawY >> 4) / CountsPerG;
	out.z = static_cast<float>(rawZ >> 4) / CountsPerG;

	return true;
}
