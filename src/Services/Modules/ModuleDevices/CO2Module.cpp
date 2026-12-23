#include "CO2Module.h"
#include "Memory/ObjectMemory.h"

std::array<Modules::PinMode, Modules::BusPins::IOCount> CO2Module::PinModes(const Config& config){
	std::array<Modules::PinMode, Modules::BusPins::IOCount> modes = {};
	modes[config.analogPin] = Modules::PinMode::Input;

	return modes;
}

CO2Module::CO2Module(const Modules::BusPins& pins, const Config& config) : Super(ModuleType, pins){
	static constexpr adc_oneshot_chan_cfg_t cfg = {
			.atten = ADC_ATTEN_DB_12,
			.bitwidth = ADC_BITWIDTH_12
	};

	adc_pin = newObject<ADCReader>(this, static_cast<gpio_num_t>(pins.subAddressPins[config.analogPin].inputPort), cfg, true);
}

CO2Module::~CO2Module() noexcept{
	if(adc_pin.isValid()){
		delete *adc_pin;
	}
}

uint32_t CO2Module::getReading(){
	return static_cast<uint32_t>(adc_pin->sample());
}

bool CO2Module::isOK(){
	return getReading() > OKThreshold;
}
