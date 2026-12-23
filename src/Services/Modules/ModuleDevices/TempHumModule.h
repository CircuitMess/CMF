#ifndef CMF_TEMPHUMMODULE_H
#define CMF_TEMPHUMMODULE_H

#include "Object/Class.h"
#include "Services/Modules/ModuleDevice.h"
#include <array>

class TempHumModule : public ModuleDevice {
	GENERATED_BODY(TempHumModule, ModuleDevice, CONSTRUCTOR_PACK(const Modules::BusPins&))

public:
	struct Config {
		uint8_t i2cAddress;
	};

	static constexpr Modules::Type ModuleType = Modules::Type::TempHum;

	static std::array<Modules::PinMode, Modules::BusPins::IOCount> PinModes(const Config& config);

	TempHumModule(const Modules::BusPins& busPins = {}, const Config& config = {});

	/**
	 * Fetches new data from sensor
	 */
	void sample();

	/**
	 * Returns last read temperature reading
	 * @return Temperature in degrees celsius [°C]
	 */
	int16_t getTemperature() const;

	/**
	 * Returns last read humidity reading
	 * @return Humidity in percent [%]
	 */
	uint8_t getHumidity() const;


private:
	std::unique_ptr<I2CDevice> i2c;

	int16_t temp = 0;
	uint8_t hum = 0;

	std::array<uint8_t, 6> readData();

	static float getHumidity(const std::array<uint8_t, 6>& data);

	static float getTemp(const std::array<uint8_t, 6>& data);
};


#endif //CMF_TEMPHUMMODULE_H
