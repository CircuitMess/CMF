#include "LEDModule.h"
#include "Log/Log.h"

DEFINE_LOG(LEDModule)

std::array<Modules::PinMode, Modules::BusPins::IOCount> LEDModule::PinModes(const Config& config){
	std::array<Modules::PinMode, Modules::BusPins::IOCount> modes = {};
	modes[config.ledPin] = Modules::PinMode::Output;

	return modes;
}

LEDModule::LEDModule(const Modules::BusPins& busPins, const Config& config) : Super(ModuleType, busPins), config(config){
	set(false);
}

void LEDModule::set(bool state){
	setLevel(state ? 1.0f : 0.0f);
}

void LEDModule::setLevel(float level){
	CMF_LOG(LEDModule, LogLevel::Info, "Setting LED level to %.2f", level);
	if(pins.subAddressPins[config.ledPin].outputDriver){
		pins.subAddressPins[config.ledPin].outputDriver->write(pins.subAddressPins[config.ledPin].outputPort, level);
	}else{
		CMF_LOG(LEDModule, LogLevel::Warning, "No output driver assigned for LED module pin");
	}
}
