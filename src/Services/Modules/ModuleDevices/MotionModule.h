#ifndef CMF_MOTIONMODULE_H
#define CMF_MOTIONMODULE_H

#include "Object/Class.h"
#include "Services/Modules/ModuleDevice.h"
#include "Thread/Threaded.h"
#include <array>

class MotionModule : public ModuleDevice {
	GENERATED_BODY(MotionModule, ModuleDevice, CONSTRUCTOR_PACK(const Modules::BusPins&))

public:
	static constexpr uint8_t MaxLEDCount = 2;

	struct Config {
		uint8_t sensePin;
		uint8_t ledCount;
		std::array<uint8_t, MaxLEDCount> ledPins;
	};

	static constexpr Modules::Type ModuleType = Modules::Type::Motion;

	static std::array<Modules::PinMode, Modules::BusPins::IOCount> PinModes(const Config& config);

	MotionModule(const Modules::BusPins& busPins = {}, const Config& config = {});
	~MotionModule() noexcept override;
	void setLEDs(bool state);
	void setLED(uint8_t led, bool state);

	bool getState() const;

private:
	IRAM_ATTR static void isr(void* arg);

	static constexpr uint32_t IdleWaitMs = 100;
	static constexpr uint32_t DebounceMs = 200;

	const Config config;

	std::atomic_bool active = false;
	gpio_num_t pin;
	bool debouncing = false;

	std::unique_ptr<Threaded> thread;
	SemaphoreHandle_t sem;
};


#endif //CMF_MOTIONMODULE_H
