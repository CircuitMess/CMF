#include "AXP2101.h"
#include "Log/Log.h"
#include <algorithm>

DEFINE_LOG(AXP2101);

const std::array<AXP2101::RailDef, 14> AXP2101::Rails = {{
	{ Register::DCDCControl, 1 << 0, Register::DCDC1Voltage, 0x1F },
	{ Register::DCDCControl, 1 << 1, Register::DCDC2Voltage, 0x7F },
	{ Register::DCDCControl, 1 << 2, Register::DCDC3Voltage, 0x7F },
	{ Register::DCDCControl, 1 << 3, Register::DCDC4Voltage, 0x7F },
	{ Register::DCDCControl, 1 << 4, Register::DCDC5Voltage, 0x1F },
	{ Register::LDOControl1, 1 << 0, Register::ALDO1Voltage, 0x1F },
	{ Register::LDOControl1, 1 << 1, Register::ALDO2Voltage, 0x1F },
	{ Register::LDOControl1, 1 << 2, Register::ALDO3Voltage, 0x1F },
	{ Register::LDOControl1, 1 << 3, Register::ALDO4Voltage, 0x1F },
	{ Register::LDOControl1, 1 << 4, Register::BLDO1Voltage, 0x1F },
	{ Register::LDOControl1, 1 << 5, Register::BLDO2Voltage, 0x1F },
	{ Register::LDOControl1, 1 << 6, Register::CPUSLDOVoltage, 0x1F },
	{ Register::LDOControl1, 1 << 7, Register::DLDO1Voltage, 0x1F },
	{ Register::LDOControl2, 1 << 0, Register::DLDO2Voltage, 0x1F }
}};

const std::array<AXP2101::VoltageRange, 18> AXP2101::VoltageRanges = {{
	{ Rail::DCDC1, 1500, 3400, 100, 0 },
	{ Rail::DCDC2, 500, 1200, 10, 0 },
	{ Rail::DCDC2, 1220, 1540, 20, 71 },
	{ Rail::DCDC3, 500, 1200, 10, 0 },
	{ Rail::DCDC3, 1220, 1540, 20, 71 },
	{ Rail::DCDC4, 500, 1200, 10, 0 },
	{ Rail::DCDC4, 1220, 1840, 20, 71 },
	{ Rail::DCDC5, 1400, 3700, 100, 0 },
	{ Rail::DCDC5, 1200, 1200, 100, 25 },
	{ Rail::ALDO1, 500, 3500, 100, 0 },
	{ Rail::ALDO2, 500, 3500, 100, 0 },
	{ Rail::ALDO3, 500, 3500, 100, 0 },
	{ Rail::ALDO4, 500, 3500, 100, 0 },
	{ Rail::BLDO1, 500, 3500, 100, 0 },
	{ Rail::BLDO2, 500, 3500, 100, 0 },
	{ Rail::CPUSLDO, 500, 1400, 50, 0 },
	{ Rail::DLDO1, 500, 3300, 100, 0 },
	{ Rail::DLDO2, 500, 1400, 50, 0 }
}};

AXP2101::AXP2101(I2CMaster* i2c, uint8_t addr, Config config){
	if(i2c == nullptr){
		CMF_LOG(AXP2101, LogLevel::Error, "I2C master is null, aborting initialization");
		return;
	}

	dev = i2c->addDevice(addr);
	if(!dev){
		CMF_LOG(AXP2101, LogLevel::Error, "I2C device is null");
		return;
	}

	const uint8_t channels = ADCBatteryVoltage | ADCSystemVoltage;
	if(!updateReg(Register::ADCChannelControl, channels, channels)){
		CMF_LOG(AXP2101, LogLevel::Error, "Enabling voltage measurement failed");
	}

	if(!applyConfig(config)){
		CMF_LOG(AXP2101, LogLevel::Error, "Applying configuration failed");
	}
}

bool AXP2101::isVbusGood(){
	uint8_t status = 0;
	if(!readReg(Register::Status1, status)){
		return false;
	}

	return (status & Status1VbusGood) != 0;
}

AXP2101::ChargeStatus AXP2101::getChargeStatus(){
	uint8_t status = 0;
	if(!readReg(Register::Status2, status)){
		return ChargeStatus::NotCharging;
	}

	const uint8_t value = status & Status2ChargeStatusMask;
	if(value > static_cast<uint8_t>(ChargeStatus::NotCharging)){
		return ChargeStatus::NotCharging;
	}

	return static_cast<ChargeStatus>(value);
}

uint16_t AXP2101::getBatteryVoltage(){
	return readVoltage(Register::BatteryVoltageHigh, Register::BatteryVoltageLow);
}

uint16_t AXP2101::getSystemVoltage(){
	return readVoltage(Register::SystemVoltageHigh, Register::SystemVoltageLow);
}

uint8_t AXP2101::getBatteryPercent(){
	uint8_t percent = 0;
	if(!readReg(Register::BatteryPercent, percent)){
		return 0;
	}

	return percent;
}

AXP2101::PowerOnSource AXP2101::getPowerOnSource(){
	uint8_t status = 0;
	if(!readReg(Register::PowerOnStatus, status)){
		return PowerOnSource::None;
	}

	return static_cast<PowerOnSource>(status);
}

AXP2101::PowerOffSource AXP2101::getPowerOffSource(){
	uint8_t status = 0;
	if(!readReg(Register::PowerOffStatus, status)){
		return PowerOffSource::None;
	}

	return static_cast<PowerOffSource>(status);
}

bool AXP2101::powerOff(){
	return updateReg(Register::CommonConfig, CommonConfigPowerOff, CommonConfigPowerOff);
}

bool AXP2101::setPowerOnTime(PowerOnTime time){
	return updateReg(Register::PowerKeyTiming, PowerOnTimeMask, static_cast<uint8_t>(time));
}

bool AXP2101::setPowerOffTime(PowerOffTime time){
	const uint8_t value = static_cast<uint8_t>(static_cast<uint8_t>(time) << PowerOffTimeShift);
	return updateReg(Register::PowerKeyTiming, PowerOffTimeMask, value);
}

bool AXP2101::setKeyHoldPowerOff(bool enabled){
	const uint8_t value = enabled ? PowerOffEnableKeyHold : static_cast<uint8_t>(0);
	return updateReg(Register::PowerOffEnable, PowerOffEnableKeyHold | PowerOffEnableKeyHoldRestart, value);
}

bool AXP2101::enableInterrupts(uint32_t mask){
	bool success = true;

	for(size_t i = 0; i < InterruptRegisterCount; i++){
		const uint8_t bits = static_cast<uint8_t>(mask >> (8 * i));
		if(bits == 0){
			continue;
		}

		if(!updateReg(InterruptEnableRegisters[i], bits, bits)){
			success = false;
		}
	}

	return success;
}

bool AXP2101::disableInterrupts(uint32_t mask){
	bool success = true;

	for(size_t i = 0; i < InterruptRegisterCount; i++){
		const uint8_t bits = static_cast<uint8_t>(mask >> (8 * i));
		if(bits == 0){
			continue;
		}

		if(!updateReg(InterruptEnableRegisters[i], bits, 0)){
			success = false;
		}
	}

	return success;
}

uint32_t AXP2101::getInterruptStatus(uint32_t mask){
	uint32_t status = 0;

	for(size_t i = 0; i < InterruptRegisterCount; i++){
		const uint8_t bits = static_cast<uint8_t>(mask >> (8 * i));
		if(bits == 0){
			continue;
		}

		uint8_t value = 0;
		if(!readReg(InterruptStatusRegisters[i], value)){
			continue;
		}

		status |= static_cast<uint32_t>(value & bits) << (8 * i);
	}

	return status;
}

bool AXP2101::clearInterrupts(uint32_t mask){
	bool success = true;

	for(size_t i = 0; i < InterruptRegisterCount; i++){
		const uint8_t bits = static_cast<uint8_t>(mask >> (8 * i));
		if(bits == 0){
			continue;
		}

		if(!writeReg(InterruptStatusRegisters[i], bits)){
			success = false;
		}
	}

	return success;
}

bool AXP2101::setSystemPowerOffVoltage(uint16_t millivolts){
	if(millivolts < SystemPowerOffVoltageMin || millivolts > SystemPowerOffVoltageMax){
		return false;
	}

	const uint8_t value = static_cast<uint8_t>((millivolts - SystemPowerOffVoltageMin) / SystemPowerOffVoltageStep);
	return updateReg(Register::SystemPowerOffVoltage, SystemPowerOffVoltageMask, value);
}

bool AXP2101::setLowBatteryShutdownThreshold(uint8_t percent){
	const uint8_t value = std::min(percent, LowBatteryShutdownMax);
	return updateReg(Register::LowBatteryWarning, LowBatteryShutdownMask, value);
}

bool AXP2101::setDCDCLowVoltagePowerOff(bool enabled){
	const uint8_t value = enabled ? DCDCLowVoltagePowerOffMask : static_cast<uint8_t>(0);
	return updateReg(Register::DCDCProtection, DCDCLowVoltagePowerOffMask, value);
}

bool AXP2101::setChargeCurrent(uint16_t milliamps){
	uint8_t code = 0;

	if(milliamps == 0){
		code = 0;
	}else if(milliamps >= ChargeCurrentFineMin && milliamps <= ChargeCurrentFineMax && milliamps % ChargeCurrentFineStep == 0){
		code = static_cast<uint8_t>(milliamps / ChargeCurrentFineStep);
	}else if(milliamps > ChargeCurrentFineMax && milliamps <= ChargeCurrentMax && milliamps % ChargeCurrentCoarseStep == 0){
		code = static_cast<uint8_t>(ChargeCurrentFineMaxCode + (milliamps - ChargeCurrentFineMax) / ChargeCurrentCoarseStep);
	}else{
		return false;
	}

	return updateReg(Register::ChargeCurrent, ChargeCurrentMask, code);
}

bool AXP2101::setChargeVoltage(uint16_t millivolts){
	for(size_t code = ChargeVoltageMinCode; code < ChargeVoltageCount; code++){
		if(ChargeVoltages[code] == millivolts){
			return updateReg(Register::ChargeVoltage, ChargeVoltageMask, static_cast<uint8_t>(code));
		}
	}

	return false;
}

bool AXP2101::setRailEnabled(Rail rail, bool enabled){
	const RailDef* def = findRail(rail);
	if(def == nullptr){
		return false;
	}

	const uint8_t value = enabled ? def->enableMask : static_cast<uint8_t>(0);
	return updateReg(def->enableReg, def->enableMask, value);
}

bool AXP2101::isRailEnabled(Rail rail){
	const RailDef* def = findRail(rail);
	if(def == nullptr){
		return false;
	}

	uint8_t value = 0;
	if(!readReg(def->enableReg, value)){
		return false;
	}

	return (value & def->enableMask) != 0;
}

bool AXP2101::setRailVoltage(Rail rail, uint16_t millivolts){
	const RailDef* def = findRail(rail);
	if(def == nullptr){
		return false;
	}

	for(const VoltageRange& range : VoltageRanges){
		if(range.rail != rail || millivolts < range.minMv || millivolts > range.maxMv || (millivolts - range.minMv) % range.stepMv != 0){
			continue;
		}

		const uint8_t code = static_cast<uint8_t>(range.firstCode + (millivolts - range.minMv) / range.stepMv);
		return updateReg(def->voltageReg, def->voltageMask, code);
	}

	return false;
}

uint16_t AXP2101::getRailVoltage(Rail rail){
	const RailDef* def = findRail(rail);
	if(def == nullptr){
		return 0;
	}

	uint8_t value = 0;
	if(!readReg(def->voltageReg, value)){
		return 0;
	}

	const uint8_t code = value & def->voltageMask;
	for(const VoltageRange& range : VoltageRanges){
		const uint8_t lastCode = static_cast<uint8_t>(range.firstCode + (range.maxMv - range.minMv) / range.stepMv);
		if(range.rail != rail || code < range.firstCode || code > lastCode){
			continue;
		}

		return static_cast<uint16_t>(range.minMv + (code - range.firstCode) * range.stepMv);
	}

	return 0;
}

bool AXP2101::applyConfig(const Config& config){
	bool success = true;

	if(config.interrupts.has_value()){
		const uint32_t all = static_cast<uint32_t>(Interrupt::All);
		const uint32_t enabled = config.interrupts.value() & all;
		success = disableInterrupts(all & ~enabled) && success;
		success = clearInterrupts(all) && success;
		success = enableInterrupts(enabled) && success;
	}

	if(config.powerOnTime.has_value()){
		success = setPowerOnTime(config.powerOnTime.value()) && success;
	}

	if(config.powerOffTime.has_value()){
		success = setPowerOffTime(config.powerOffTime.value()) && success;
	}

	if(config.keyHoldPowerOff.has_value()){
		success = setKeyHoldPowerOff(config.keyHoldPowerOff.value()) && success;
	}

	return success;
}

const AXP2101::RailDef* AXP2101::findRail(Rail rail){
	const size_t index = static_cast<size_t>(rail);
	if(index >= Rails.size()){
		return nullptr;
	}

	return &Rails[index];
}

bool AXP2101::readReg(Register reg, uint8_t& value){
	if(!dev){
		return false;
	}

	return dev->readRegister(static_cast<uint8_t>(reg), value, I2CWait) == ESP_OK;
}

bool AXP2101::writeReg(Register reg, uint8_t value){
	if(!dev){
		return false;
	}

	return dev->writeRegister(static_cast<uint8_t>(reg), value, I2CWait) == ESP_OK;
}

bool AXP2101::updateReg(Register reg, uint8_t mask, uint8_t value){
	std::lock_guard<std::mutex> lock(mutex);

	uint8_t current = 0;
	if(!readReg(reg, current)){
		return false;
	}

	const uint8_t next = static_cast<uint8_t>((current & ~mask) | (value & mask));
	return writeReg(reg, next);
}

uint16_t AXP2101::readVoltage(Register highReg, Register lowReg){
	std::lock_guard<std::mutex> lock(mutex);

	uint8_t high = 0;
	uint8_t low = 0;
	if(!readReg(highReg, high) || !readReg(lowReg, low)){
		return 0;
	}

	return static_cast<uint16_t>(((high & VoltageHighMask) << 8) | low);
}
