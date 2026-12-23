#include "PhotoresModule.h"
#include "Memory/ObjectMemory.h"
#include <algorithm>

std::array<Modules::PinMode, Modules::BusPins::IOCount> PhotoresModule::PinModes(const Config& config){
	return {};
}

PhotoresModule::PhotoresModule(const Modules::BusPins& busPins, const Config& config) : Super(ModuleType, busPins){
	if(busPins.subAddressPins[config.analogPin].inputDriver != nullptr){
		reader = newObject<ADCReader>(this, static_cast<gpio_num_t>(busPins.subAddressPins[config.analogPin].inputPort), AdcConfig, false);
	}
}

PhotoresModule::~PhotoresModule() noexcept{
	if(reader.isValid()){
		delete *reader;
	}
}

float PhotoresModule::getLevel(){
	if(!reader.isValid()){
		return 0.0f;
	}

	return std::clamp(reader->sample() * 100.0f / AdcMax, 0.0f, 100.0f);
}
