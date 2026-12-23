#ifndef CMF_PHOTORESMODULE_H
#define CMF_PHOTORESMODULE_H

#include "Object/Class.h"
#include "Services/Modules/ModuleDevice.h"
#include "Services/ADCReader.h"
#include <esp_adc/adc_oneshot.h>
#include <array>

class PhotoresModule : public ModuleDevice {
	GENERATED_BODY(PhotoresModule, ModuleDevice, CONSTRUCTOR_PACK(const Modules::BusPins&))

public:
	struct Config {
		uint8_t analogPin;
	};

	static constexpr Modules::Type ModuleType = Modules::Type::PhotoRes;

	static std::array<Modules::PinMode, Modules::BusPins::IOCount> PinModes(const Config& config);

	PhotoresModule(const Modules::BusPins& busPins = {}, const Config& config = {});
	~PhotoresModule() noexcept override;

	float getLevel();

private:
	static constexpr float AdcMax = 4095.0f;
	static constexpr adc_oneshot_chan_cfg_t AdcConfig = { .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12 };

	StrongObjectPtr<ADCReader> reader;
};


#endif //CMF_PHOTORESMODULE_H
