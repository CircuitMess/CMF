#ifndef CMF_MODULETYPE_H
#define CMF_MODULETYPE_H

#include "Drivers/Interface/InputDriver.h"
#include "Drivers/Interface/OutputDriver.h"
#include "Periphery/I2CMaster.h"

namespace Modules {

enum class Type : uint8_t {
	Unknown = 0,
#ifdef CONFIG_CMF_MODULE_TEMPHUM
	TempHum,
#endif
#ifdef CONFIG_CMF_MODULE_LED
	LED,
#endif
#ifdef CONFIG_CMF_MODULE_MOTION
	Motion,
#endif
#ifdef CONFIG_CMF_MODULE_CO2
	CO2,
#endif
#ifdef CONFIG_CMF_MODULE_IR
	IR,
#endif
#ifdef CONFIG_CMF_MODULE_PERFBOARD
	PerfBoard,
#endif
#ifdef CONFIG_CMF_MODULE_PHOTORES
	PhotoRes,
#endif
#ifdef CONFIG_CMF_MODULE_ACCELEROMETER
	Accelerometer,
#endif

	COUNT
};

/**
 * Helper struct for pins which can be input and output, depending on Module type.
 */
struct IOPin {
	InputDriver* inputDriver;
	OutputDriver* outputDriver;
	int inputPort;
	int outputPort;
};
struct BusPins {
	static constexpr uint8_t IOCount = 6;

	InputPin addr[6], detPins[2];
	I2CMaster* i2c;
	IOPin subAddressPins[IOCount];
};

/**
 * Enumeration of pin modes for specific UMAX modules bus pin.
 *
 * If pin is unused, leave it at default (None)
 */
enum class PinMode : uint8_t {
	None, Input, Output
};

}

#endif //CMF_MODULETYPE_H
