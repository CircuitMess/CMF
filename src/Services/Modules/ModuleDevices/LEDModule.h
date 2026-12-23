#ifndef CMF_LEDMODULE_H
#define CMF_LEDMODULE_H

#include "Object/Class.h"
#include "Services/Modules/ModuleDevice.h"
#include <array>

class LEDModule : public ModuleDevice {
	GENERATED_BODY(LEDModule, ModuleDevice, CONSTRUCTOR_PACK(const Modules::BusPins&))

public:
	struct Config {
		uint8_t ledPin;
	};

	static constexpr Modules::Type ModuleType = Modules::Type::LED;

	static std::array<Modules::PinMode, Modules::BusPins::IOCount> PinModes(const Config& config);

	LEDModule(const Modules::BusPins& busPins = {}, const Config& config = {});

	void set(bool state);
	void setLevel(float level);

private:
	const Config config;
};


#endif //CMF_LEDMODULE_H
