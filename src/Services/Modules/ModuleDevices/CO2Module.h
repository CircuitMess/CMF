#ifndef CMF_CO2MODULE_H
#define CMF_CO2MODULE_H

#include "Object/Class.h"
#include "Services/Modules/ModuleDevice.h"
#include "Services/ADCReader.h"
#include <array>

class CO2Module : public ModuleDevice{
	GENERATED_BODY(CO2Module, ModuleDevice, CONSTRUCTOR_PACK(const Modules::BusPins&))

public:
	struct Config {
		uint8_t analogPin;
	};

	static constexpr Modules::Type ModuleType = Modules::Type::CO2;

	static std::array<Modules::PinMode, Modules::BusPins::IOCount> PinModes(const Config& config);

	CO2Module(const Modules::BusPins& pins = {}, const Config& config = {});
	~CO2Module() noexcept override;

	uint32_t getReading();

	bool isOK();
private:
	static constexpr uint32_t OKThreshold = 1100;
	StrongObjectPtr<ADCReader> adc_pin;
};


#endif //CMF_CO2MODULE_H
