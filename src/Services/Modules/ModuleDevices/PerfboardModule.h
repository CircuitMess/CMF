#ifndef CMF_PERFBOARDMODULE_H
#define CMF_PERFBOARDMODULE_H

#include "Object/Class.h"
#include "Services/Modules/ModuleDevice.h"
#include "Services/ADCReader.h"
#include "Drivers/Output/OutputPWM.h"
#include "Periphery/I2CDevice.h"
#include <esp_adc/adc_oneshot.h>
#include <freertos/FreeRTOS.h>
#include <memory>
#include <array>

class PerfboardModule : public ModuleDevice{
	GENERATED_BODY(PerfboardModule, ModuleDevice, CONSTRUCTOR_PACK(const Modules::BusPins&))

public:
	static constexpr size_t OutputCount = 2;

	struct Config {
		std::array<uint8_t, OutputCount> ioPins;
		uint8_t analogPin;
	};

	static constexpr Modules::Type ModuleType = Modules::Type::PerfBoard;

	static std::array<Modules::PinMode, Modules::BusPins::IOCount> PinModes(const Config& config);

	enum class Pin : uint8_t {
		IO1 = 1, IO2 = 2, IO6 = 6
	};

	enum class Mode : uint8_t {
		Input, InputPullup, Output
	};

	PerfboardModule(const Modules::BusPins& busPins = {}, const Config& config = {});
	~PerfboardModule() noexcept override;

	void configure(Pin pin, Mode mode);
	void writeDigital(Pin pin, bool high);
	void writeLevel(Pin pin, uint8_t level);
	void writeFrequency(Pin pin, uint16_t frequency);
	bool readDigital(Pin pin);
	float readLevel();
	bool transfer(uint8_t address, const uint8_t* tx, uint8_t txLength, uint8_t* rx, uint8_t rxLength);

private:
	static constexpr uint16_t PwmFrequency = 5000;
	static constexpr uint8_t LevelMax = 255;
	static constexpr uint8_t LevelHighThreshold = 128;
	static constexpr float ToneDuty = 0.5f;
	static constexpr float AdcMax = 4095.0f;
	static constexpr float AdcHighThreshold = 2048.0f;
	static constexpr TickType_t TransferTimeout = 50;
	static constexpr adc_oneshot_chan_cfg_t AdcConfig = { .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12 };

	const Config config;
	Mode modes[OutputCount] = { Mode::Input, Mode::Input };
	bool tone[OutputCount] = { false, false };
	StrongObjectPtr<ADCReader> reader;
	std::unique_ptr<I2CDevice> device;
	uint8_t deviceAddress = 0;

	OutputPWM* getPWM(size_t index) const;
	void writeOutput(size_t index, float value);
};


#endif //CMF_PERFBOARDMODULE_H
