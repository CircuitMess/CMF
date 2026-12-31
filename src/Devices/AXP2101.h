#ifndef CMF_AXP2101_H
#define CMF_AXP2101_H

#include "Object/Class.h"
#include "Object/Object.h"
#include "Periphery/I2CMaster.h"
#include "Periphery/I2CDevice.h"
#include <freertos/FreeRTOS.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>

/**
 * Single-cell PMIC with charger and fuel gauge, 5 DCDC and 9 LDO rails.
 * https://www.lcsc.com/product-detail/C3036461.html
 */
class AXP2101 : public Object {
public:
	struct Config;
	GENERATED_BODY(AXP2101, Object, CONSTRUCTOR_PACK(I2CMaster*, uint8_t, AXP2101::Config))

public:
	static constexpr uint8_t DefaultAddress = 0x34;

	enum class ChargeStatus : uint8_t {
		TrickleCharge,
		PreCharge,
		ConstantCurrent,
		ConstantVoltage,
		Done,
		NotCharging
	};

	enum class PowerOnSource : uint8_t {
		None = 0,
		PowerKey = 1 << 0,
		IrqPin = 1 << 1,
		VbusInsert = 1 << 2,
		BatteryCharged = 1 << 3,
		BatteryInsert = 1 << 4,
		EnablePin = 1 << 5
	};

	enum class PowerOffSource : uint8_t {
		None = 0,
		PowerKey = 1 << 0,
		Software = 1 << 1,
		EnablePin = 1 << 2,
		SystemUndervoltage = 1 << 3,
		VbusOvervoltage = 1 << 4,
		DCDCUndervoltage = 1 << 5,
		DCDCOvervoltage = 1 << 6,
		DieOvertemperature = 1 << 7
	};

	enum class PowerOnTime : uint8_t {
		Ms128,
		Ms512,
		Ms1000,
		Ms2000
	};

	enum class PowerOffTime : uint8_t {
		S4,
		S6,
		S8,
		S10
	};

	enum class Interrupt : uint32_t {
		None = 0,
		BatteryUnderTemperatureWork = 1 << 0,
		BatteryOverTemperatureWork = 1 << 1,
		BatteryUnderTemperatureCharge = 1 << 2,
		BatteryOverTemperatureCharge = 1 << 3,
		GaugeNewPercent = 1 << 4,
		GaugeWatchdogTimeout = 1 << 5,
		LowBatteryShutdown = 1 << 6,
		LowBatteryWarning = 1 << 7,
		PowerKeyRelease = 1 << 8,
		PowerKeyPress = 1 << 9,
		PowerKeyLongPress = 1 << 10,
		PowerKeyShortPress = 1 << 11,
		BatteryRemove = 1 << 12,
		BatteryInsert = 1 << 13,
		VbusRemove = 1 << 14,
		VbusInsert = 1 << 15,
		BatteryOvervoltage = 1 << 16,
		ChargerTimerExpire = 1 << 17,
		DieOvertemperature = 1 << 18,
		ChargeStart = 1 << 19,
		ChargeDone = 1 << 20,
		LDOOvercurrent = 1 << 22,
		WatchdogExpire = 1 << 23,
		All = 0xDFFFFF
	};

	enum class Rail : uint8_t {
		DCDC1,
		DCDC2,
		DCDC3,
		DCDC4,
		DCDC5,
		ALDO1,
		ALDO2,
		ALDO3,
		ALDO4,
		BLDO1,
		BLDO2,
		CPUSLDO,
		DLDO1,
		DLDO2
	};

	struct Config {
		std::optional<uint32_t> interrupts;
		std::optional<PowerOnTime> powerOnTime;
		std::optional<PowerOffTime> powerOffTime;
		std::optional<bool> keyHoldPowerOff;
	};

	explicit AXP2101(I2CMaster* i2c = nullptr, uint8_t addr = DefaultAddress, Config config = {});

	bool isVbusGood();
	ChargeStatus getChargeStatus();
	uint16_t getBatteryVoltage();
	uint16_t getSystemVoltage();
	uint8_t getBatteryPercent();

	PowerOnSource getPowerOnSource();
	PowerOffSource getPowerOffSource();
	bool powerOff();

	bool enableInterrupts(uint32_t mask);
	bool disableInterrupts(uint32_t mask);
	uint32_t getInterruptStatus(uint32_t mask = static_cast<uint32_t>(Interrupt::All));
	bool clearInterrupts(uint32_t mask);

	bool setSystemPowerOffVoltage(uint16_t millivolts);
	bool setLowBatteryShutdownThreshold(uint8_t percent);
	bool setDCDCLowVoltagePowerOff(bool enabled);

	bool setChargeCurrent(uint16_t milliamps);
	bool setChargeVoltage(uint16_t millivolts);

	bool setRailEnabled(Rail rail, bool enabled);
	bool isRailEnabled(Rail rail);
	bool setRailVoltage(Rail rail, uint16_t millivolts);
	uint16_t getRailVoltage(Rail rail);

private:
	enum class Register : uint8_t {
		Status1 = 0x00,
		Status2 = 0x01,
		CommonConfig = 0x10,
		LowBatteryWarning = 0x1A,
		PowerOnStatus = 0x20,
		PowerOffStatus = 0x21,
		PowerOffEnable = 0x22,
		DCDCProtection = 0x23,
		SystemPowerOffVoltage = 0x24,
		PowerKeyTiming = 0x27,
		ADCChannelControl = 0x30,
		BatteryVoltageHigh = 0x34,
		BatteryVoltageLow = 0x35,
		SystemVoltageHigh = 0x3A,
		SystemVoltageLow = 0x3B,
		InterruptEnable1 = 0x40,
		InterruptEnable2 = 0x41,
		InterruptEnable3 = 0x42,
		InterruptStatus1 = 0x48,
		InterruptStatus2 = 0x49,
		InterruptStatus3 = 0x4A,
		ChargeCurrent = 0x62,
		ChargeVoltage = 0x64,
		DCDCControl = 0x80,
		DCDC1Voltage = 0x82,
		DCDC2Voltage = 0x83,
		DCDC3Voltage = 0x84,
		DCDC4Voltage = 0x85,
		DCDC5Voltage = 0x86,
		LDOControl1 = 0x90,
		LDOControl2 = 0x91,
		ALDO1Voltage = 0x92,
		ALDO2Voltage = 0x93,
		ALDO3Voltage = 0x94,
		ALDO4Voltage = 0x95,
		BLDO1Voltage = 0x96,
		BLDO2Voltage = 0x97,
		CPUSLDOVoltage = 0x98,
		DLDO1Voltage = 0x99,
		DLDO2Voltage = 0x9A,
		BatteryPercent = 0xA4
	};

	struct RailDef {
		Register enableReg;
		uint8_t enableMask;
		Register voltageReg;
		uint8_t voltageMask;
	};

	struct VoltageRange {
		Rail rail;
		uint16_t minMv;
		uint16_t maxMv;
		uint16_t stepMv;
		uint8_t firstCode;
	};

	static constexpr uint16_t SystemPowerOffVoltageMin = 2600;
	static constexpr uint16_t SystemPowerOffVoltageMax = 3300;
	static constexpr uint16_t SystemPowerOffVoltageStep = 100;
	static constexpr uint8_t LowBatteryShutdownMax = 15;

	static constexpr uint16_t ChargeCurrentFineMin = 100;
	static constexpr uint16_t ChargeCurrentFineMax = 200;
	static constexpr uint16_t ChargeCurrentFineStep = 25;
	static constexpr uint16_t ChargeCurrentCoarseStep = 100;
	static constexpr uint16_t ChargeCurrentMax = 1000;

	static constexpr size_t InterruptRegisterCount = 3;
	static constexpr Register InterruptEnableRegisters[InterruptRegisterCount] = { Register::InterruptEnable1, Register::InterruptEnable2, Register::InterruptEnable3 };
	static constexpr Register InterruptStatusRegisters[InterruptRegisterCount] = { Register::InterruptStatus1, Register::InterruptStatus2, Register::InterruptStatus3 };

	static constexpr size_t ChargeVoltageCount = 6;
	static constexpr size_t ChargeVoltageMinCode = 1;
	static constexpr uint16_t ChargeVoltages[ChargeVoltageCount] = { 5000, 4000, 4100, 4200, 4350, 4400 };

	static constexpr uint8_t Status1VbusGood = 1 << 5;
	static constexpr uint8_t Status2ChargeStatusMask = 0x07;
	static constexpr uint8_t CommonConfigPowerOff = 1 << 0;
	static constexpr uint8_t PowerOffEnableKeyHoldRestart = 1 << 0;
	static constexpr uint8_t PowerOffEnableKeyHold = 1 << 1;
	static constexpr uint8_t PowerOnTimeMask = 0x03;
	static constexpr uint8_t PowerOffTimeMask = 0x0C;
	static constexpr uint8_t PowerOffTimeShift = 2;
	static constexpr uint8_t ADCBatteryVoltage = 1 << 0;
	static constexpr uint8_t ADCSystemVoltage = 1 << 3;
	static constexpr uint8_t VoltageHighMask = 0x3F;
	static constexpr uint8_t SystemPowerOffVoltageMask = 0x07;
	static constexpr uint8_t LowBatteryShutdownMask = 0x0F;
	static constexpr uint8_t DCDCLowVoltagePowerOffMask = 0x1F;
	static constexpr uint8_t ChargeCurrentMask = 0x1F;
	static constexpr uint8_t ChargeCurrentFineMaxCode = 8;
	static constexpr uint8_t ChargeVoltageMask = 0x07;
	static constexpr TickType_t I2CWait = pdMS_TO_TICKS(100);

	static const std::array<RailDef, 14> Rails;
	static const std::array<VoltageRange, 18> VoltageRanges;

	std::unique_ptr<I2CDevice> dev;
	std::mutex mutex;

	static const RailDef* findRail(Rail rail);

	bool applyConfig(const Config& config);
	bool setPowerOnTime(PowerOnTime time);
	bool setPowerOffTime(PowerOffTime time);
	bool setKeyHoldPowerOff(bool enabled);

	bool readReg(Register reg, uint8_t& value);
	bool writeReg(Register reg, uint8_t value);
	bool updateReg(Register reg, uint8_t mask, uint8_t value);
	uint16_t readVoltage(Register highReg, Register lowReg);
};

#endif
