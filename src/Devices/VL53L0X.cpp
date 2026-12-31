#include "VL53L0X.h"
#include "Log/Log.h"
#include "Util/stdafx.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

DEFINE_LOG(VL53L0X);

const std::array<VL53L0X::RegisterWrite, 80> VL53L0X::DefaultTuning = {{
	{ 0xFF, 0x01 }, { 0x00, 0x00 }, { 0xFF, 0x00 }, { 0x09, 0x00 },
	{ 0x10, 0x00 }, { 0x11, 0x00 }, { 0x24, 0x01 }, { 0x25, 0xFF },
	{ 0x75, 0x00 }, { 0xFF, 0x01 }, { 0x4E, 0x2C }, { 0x48, 0x00 },
	{ 0x30, 0x20 }, { 0xFF, 0x00 }, { 0x30, 0x09 }, { 0x54, 0x00 },
	{ 0x31, 0x04 }, { 0x32, 0x03 }, { 0x40, 0x83 }, { 0x46, 0x25 },
	{ 0x60, 0x00 }, { 0x27, 0x00 }, { 0x50, 0x06 }, { 0x51, 0x00 },
	{ 0x52, 0x96 }, { 0x56, 0x08 }, { 0x57, 0x30 }, { 0x61, 0x00 },
	{ 0x62, 0x00 }, { 0x64, 0x00 }, { 0x65, 0x00 }, { 0x66, 0xA0 },
	{ 0xFF, 0x01 }, { 0x22, 0x32 }, { 0x47, 0x14 }, { 0x49, 0xFF },
	{ 0x4A, 0x00 }, { 0xFF, 0x00 }, { 0x7A, 0x0A }, { 0x7B, 0x00 },
	{ 0x78, 0x21 }, { 0xFF, 0x01 }, { 0x23, 0x34 }, { 0x42, 0x00 },
	{ 0x44, 0xFF }, { 0x45, 0x26 }, { 0x46, 0x05 }, { 0x40, 0x40 },
	{ 0x0E, 0x06 }, { 0x20, 0x1A }, { 0x43, 0x40 }, { 0xFF, 0x00 },
	{ 0x34, 0x03 }, { 0x35, 0x44 }, { 0xFF, 0x01 }, { 0x31, 0x04 },
	{ 0x4B, 0x09 }, { 0x4C, 0x05 }, { 0x4D, 0x04 }, { 0xFF, 0x00 },
	{ 0x44, 0x00 }, { 0x45, 0x20 }, { 0x47, 0x08 }, { 0x48, 0x28 },
	{ 0x67, 0x00 }, { 0x70, 0x04 }, { 0x71, 0x01 }, { 0x72, 0xFE },
	{ 0x76, 0x00 }, { 0x77, 0x00 }, { 0xFF, 0x01 }, { 0x0D, 0x01 },
	{ 0xFF, 0x00 }, { 0x80, 0x01 }, { 0x01, 0xF8 }, { 0xFF, 0x01 },
	{ 0x8E, 0x01 }, { 0x00, 0x01 }, { 0xFF, 0x00 }, { 0x80, 0x00 }
}};

const std::array<VL53L0X::RegisterWrite, 145> VL53L0X::ThresholdTuning = {{
	{ 0xFF, 0x00 }, { 0x80, 0x01 }, { 0xFF, 0x01 }, { 0x00, 0x00 },
	{ 0xFF, 0x01 }, { 0x4F, 0x02 }, { 0xFF, 0x0E }, { 0x00, 0x03 },
	{ 0x01, 0x84 }, { 0x02, 0x0A }, { 0x03, 0x03 }, { 0x04, 0x08 },
	{ 0x05, 0xC8 }, { 0x06, 0x03 }, { 0x07, 0x8D }, { 0x08, 0x08 },
	{ 0x09, 0xC6 }, { 0x0A, 0x01 }, { 0x0B, 0x02 }, { 0x0C, 0x00 },
	{ 0x0D, 0xD5 }, { 0x0E, 0x18 }, { 0x0F, 0x12 }, { 0x10, 0x01 },
	{ 0x11, 0x82 }, { 0x12, 0x00 }, { 0x13, 0xD5 }, { 0x14, 0x18 },
	{ 0x15, 0x13 }, { 0x16, 0x03 }, { 0x17, 0x86 }, { 0x18, 0x0A },
	{ 0x19, 0x09 }, { 0x1A, 0x08 }, { 0x1B, 0xC2 }, { 0x1C, 0x03 },
	{ 0x1D, 0x8F }, { 0x1E, 0x0A }, { 0x1F, 0x06 }, { 0x20, 0x01 },
	{ 0x21, 0x02 }, { 0x22, 0x00 }, { 0x23, 0xD5 }, { 0x24, 0x18 },
	{ 0x25, 0x22 }, { 0x26, 0x01 }, { 0x27, 0x82 }, { 0x28, 0x00 },
	{ 0x29, 0xD5 }, { 0x2A, 0x18 }, { 0x2B, 0x0B }, { 0x2C, 0x28 },
	{ 0x2D, 0x78 }, { 0x2E, 0x28 }, { 0x2F, 0x91 }, { 0x30, 0x00 },
	{ 0x31, 0x0B }, { 0x32, 0x00 }, { 0x33, 0x0B }, { 0x34, 0x00 },
	{ 0x35, 0xA1 }, { 0x36, 0x00 }, { 0x37, 0xA0 }, { 0x38, 0x00 },
	{ 0x39, 0x04 }, { 0x3A, 0x28 }, { 0x3B, 0x30 }, { 0x3C, 0x0C },
	{ 0x3D, 0x04 }, { 0x3E, 0x0F }, { 0x3F, 0x79 }, { 0x40, 0x28 },
	{ 0x41, 0x1E }, { 0x42, 0x2F }, { 0x43, 0x87 }, { 0x44, 0x00 },
	{ 0x45, 0x0B }, { 0x46, 0x00 }, { 0x47, 0x0B }, { 0x48, 0x00 },
	{ 0x49, 0xA7 }, { 0x4A, 0x00 }, { 0x4B, 0xA6 }, { 0x4C, 0x00 },
	{ 0x4D, 0x04 }, { 0x4E, 0x01 }, { 0x4F, 0x00 }, { 0x50, 0x00 },
	{ 0x51, 0x80 }, { 0x52, 0x09 }, { 0x53, 0x08 }, { 0x54, 0x01 },
	{ 0x55, 0x00 }, { 0x56, 0x0F }, { 0x57, 0x79 }, { 0x58, 0x09 },
	{ 0x59, 0x05 }, { 0x5A, 0x00 }, { 0x5B, 0x60 }, { 0x5C, 0x05 },
	{ 0x5D, 0xD1 }, { 0x5E, 0x0C }, { 0x5F, 0x3C }, { 0x60, 0x00 },
	{ 0x61, 0xD0 }, { 0x62, 0x0B }, { 0x63, 0x03 }, { 0x64, 0x28 },
	{ 0x65, 0x10 }, { 0x66, 0x2A }, { 0x67, 0x39 }, { 0x68, 0x0B },
	{ 0x69, 0x02 }, { 0x6A, 0x28 }, { 0x6B, 0x10 }, { 0x6C, 0x2A },
	{ 0x6D, 0x61 }, { 0x6E, 0x0C }, { 0x6F, 0x00 }, { 0x70, 0x0F },
	{ 0x71, 0x79 }, { 0x72, 0x00 }, { 0x73, 0x0B }, { 0x74, 0x00 },
	{ 0x75, 0x0B }, { 0x76, 0x00 }, { 0x77, 0xA1 }, { 0x78, 0x00 },
	{ 0x79, 0xA0 }, { 0x7A, 0x00 }, { 0x7B, 0x04 }, { 0xFF, 0x04 },
	{ 0x79, 0x1D }, { 0x7B, 0x27 }, { 0x96, 0x0E }, { 0x97, 0xFE },
	{ 0x98, 0x03 }, { 0x99, 0xEF }, { 0x9A, 0x02 }, { 0x9B, 0x44 },
	{ 0x73, 0x07 }, { 0x70, 0x01 }, { 0xFF, 0x01 }, { 0x00, 0x01 },
	{ 0xFF, 0x00 }
}};

VL53L0X::VL53L0X(I2CMaster* i2c, uint8_t addr) : address(addr){
	if(!i2c){
		CMF_LOG(VL53L0X, LogLevel::Error, "I2C master is null");
		return;
	}

	if(address != DefaultAddress && i2c->probe(address) != ESP_OK){
		dev = i2c->addDevice(DefaultAddress);
		if(!dev){
			CMF_LOG(VL53L0X, LogLevel::Error, "No device on default address 0x%x to assign address 0x%x to", DefaultAddress, address);
			return;
		}

		writeReg(Register::I2CSlaveDeviceAddress, address);
		if(ioError != ESP_OK){
			CMF_LOG(VL53L0X, LogLevel::Error, "Failed assigning address 0x%x", address);
			dev.reset();
			return;
		}
	}

	dev = i2c->addDevice(address);
	if(!dev){
		CMF_LOG(VL53L0X, LogLevel::Error, "I2C device is null");
		return;
	}

	if(!init()){
		CMF_LOG(VL53L0X, LogLevel::Error, "Init failed on address 0x%x", address);
		dev.reset();
		return;
	}
}

uint8_t VL53L0X::getAddress() const{
	return address;
}

void VL53L0X::setTimeout(uint32_t ms){
	timeoutMs = ms;
}

uint32_t VL53L0X::getTimeout() const{
	return timeoutMs;
}

bool VL53L0X::setSignalRateLimit(float limitMcps){
	std::lock_guard<std::mutex> lock(mutex);
	ioError = ESP_OK;

	if(limitMcps < 0 || limitMcps > SignalRateLimitMaxMcps){
		return false;
	}

	writeSignalRateLimit(limitMcps);
	return ioError == ESP_OK;
}

float VL53L0X::getSignalRateLimit(){
	std::lock_guard<std::mutex> lock(mutex);
	ioError = ESP_OK;

	return readReg16(Register::FinalRangeConfigMinCountRateRtnLimit) / SignalRateScale;
}

bool VL53L0X::setMeasurementTimingBudget(uint32_t budgetUs){
	std::lock_guard<std::mutex> lock(mutex);
	ioError = ESP_OK;

	const bool written = writeTimingBudget(budgetUs);
	return written && ioError == ESP_OK;
}

uint32_t VL53L0X::getMeasurementTimingBudget(){
	std::lock_guard<std::mutex> lock(mutex);
	ioError = ESP_OK;

	return readTimingBudget();
}

bool VL53L0X::setVcselPulsePeriod(VcselPeriodType type, uint8_t periodPclks){
	std::lock_guard<std::mutex> lock(mutex);
	ioError = ESP_OK;

	const SequenceState state = readSequenceState();
	const bool written = (type == VcselPeriodType::PreRange) ? writePreRangePeriod(periodPclks, state) : writeFinalRangePeriod(periodPclks, state);
	if(!written){
		return false;
	}

	writeTimingBudget(measurementTimingBudgetUs);

	const uint8_t sequenceConfig = readReg(Register::SystemSequenceConfig);
	performRefCalibration(SequenceConfig::PhaseCalibration);
	writeReg(Register::SystemSequenceConfig, sequenceConfig);

	return ioError == ESP_OK;
}

uint8_t VL53L0X::getVcselPulsePeriod(VcselPeriodType type){
	std::lock_guard<std::mutex> lock(mutex);
	ioError = ESP_OK;

	return readVcselPulsePeriod(type);
}

bool VL53L0X::readSingle(Measurement& measurement){
	std::lock_guard<std::mutex> lock(mutex);
	ioError = ESP_OK;

	restoreStopVariable();
	writeReg(Register::SysrangeStart, static_cast<uint8_t>(SysrangeMode::StartStop));

	if(!waitForBits(Register::SysrangeStart, static_cast<uint8_t>(SysrangeMode::StartStop), false)){
		return false;
	}

	return readMeasurement(measurement);
}

bool VL53L0X::startContinuous(uint32_t periodMs){
	std::lock_guard<std::mutex> lock(mutex);
	ioError = ESP_OK;

	restoreStopVariable();

	if(thresholdTuningRequired()){
		writeTable(ThresholdTuning);
	}

	if(periodMs == 0){
		writeReg(Register::SysrangeStart, static_cast<uint8_t>(SysrangeMode::BackToBack));
		return ioError == ESP_OK;
	}

	const uint16_t oscCalibrate = readReg16(Register::OscCalibrateVal);
	if(oscCalibrate != 0){
		periodMs *= oscCalibrate;
	}

	writeReg32(Register::SystemIntermeasurementPeriod, periodMs);
	writeReg(Register::SysrangeStart, static_cast<uint8_t>(SysrangeMode::Timed));

	return ioError == ESP_OK;
}

bool VL53L0X::stopContinuous(){
	std::lock_guard<std::mutex> lock(mutex);
	ioError = ESP_OK;

	writeReg(Register::SysrangeStart, static_cast<uint8_t>(SysrangeMode::SingleShot));
	writeReg(Register::PageSelect, 0x01);
	writeReg(Register::InternalAccess, 0x00);
	writeReg(Register::InternalStopVariable, 0x00);
	writeReg(Register::InternalAccess, 0x01);
	writeReg(Register::PageSelect, 0x00);

	if(thresholdTuningRequired()){
		writeReg(Register::PageSelect, 0x04);
		writeReg(Register::InternalThresholdTuning, 0x00);
		writeReg(Register::PageSelect, 0x00);
		writeReg(Register::PowerManagementGo1PowerForce, 0x00);
	}

	return ioError == ESP_OK;
}

bool VL53L0X::isMeasurementReady(){
	std::lock_guard<std::mutex> lock(mutex);
	ioError = ESP_OK;

	const uint8_t status = readReg(readyRegister());
	return ioError == ESP_OK && (status & readyMask()) != 0;
}

bool VL53L0X::readContinuous(Measurement& measurement){
	std::lock_guard<std::mutex> lock(mutex);
	ioError = ESP_OK;

	return readMeasurement(measurement);
}

bool VL53L0X::setInterruptConfig(InterruptMode mode, InterruptPolarity polarity){
	std::lock_guard<std::mutex> lock(mutex);
	ioError = ESP_OK;

	writeInterruptConfig(mode, polarity);
	return ioError == ESP_OK;
}

bool VL53L0X::setInterruptThresholds(uint16_t lowMm, uint16_t highMm){
	std::lock_guard<std::mutex> lock(mutex);
	ioError = ESP_OK;

	if(lowMm > ThresholdMaxMm || highMm > ThresholdMaxMm){
		return false;
	}

	writeReg16(Register::SystemThreshLow, lowMm >> 1);
	writeReg16(Register::SystemThreshHigh, highMm >> 1);

	return ioError == ESP_OK;
}

bool VL53L0X::getInterruptThresholds(uint16_t& lowMm, uint16_t& highMm){
	std::lock_guard<std::mutex> lock(mutex);
	ioError = ESP_OK;

	lowMm = readThreshold(Register::SystemThreshLow);
	highMm = readThreshold(Register::SystemThreshHigh);

	return ioError == ESP_OK;
}

bool VL53L0X::isInterruptPending(){
	std::lock_guard<std::mutex> lock(mutex);
	ioError = ESP_OK;

	const uint8_t status = readReg(Register::ResultInterruptStatus);
	return ioError == ESP_OK && (status & InterruptStatusMask) != 0;
}

bool VL53L0X::clearInterrupt(){
	std::lock_guard<std::mutex> lock(mutex);
	ioError = ESP_OK;

	const bool cleared = clearInterruptStatus();
	return cleared && ioError == ESP_OK;
}

uint16_t VL53L0X::toUint16(uint8_t msb, uint8_t lsb){
	return (msb << 8) | lsb;
}

uint8_t VL53L0X::encodeVcselPeriod(uint8_t periodPclks){
	return (periodPclks >> 1) - 1;
}

uint16_t VL53L0X::decodeVcselPeriod(uint8_t value){
	return (value + 1) << 1;
}

uint16_t VL53L0X::encodeTimeout(uint32_t mclks){
	if(mclks == 0){
		return 0;
	}

	uint32_t lsb = mclks - 1;
	uint32_t msb = 0;

	while(lsb > 0xFF){
		lsb >>= 1;
		msb++;
	}

	return (msb << 8) | lsb;
}

uint32_t VL53L0X::decodeTimeout(uint16_t value){
	const uint32_t lsb = value & 0xFF;
	const uint32_t msb = value >> 8;

	return (lsb << msb) + 1;
}

uint32_t VL53L0X::macroPeriodNs(uint16_t vcselPeriodPclks){
	return (MacroPeriodVclks * vcselPeriodPclks * PllPeriodPs + 500) / 1000;
}

uint32_t VL53L0X::mclksToMicroseconds(uint32_t mclks, uint16_t vcselPeriodPclks){
	const uint64_t periodNs = macroPeriodNs(vcselPeriodPclks);
	return (mclks * periodNs + 500) / 1000;
}

uint32_t VL53L0X::microsecondsToMclks(uint32_t us, uint16_t vcselPeriodPclks){
	const uint64_t periodNs = macroPeriodNs(vcselPeriodPclks);
	return (us * 1000ULL + periodNs / 2) / periodNs;
}

uint32_t VL53L0X::budgetBeforeFinalRangeUs(const SequenceState& state){
	uint32_t budgetUs = StartOverheadUs + EndOverheadUs;

	if(state.tcc){
		budgetUs += state.msrcDssTccUs + TccOverheadUs;
	}

	if(state.dss){
		budgetUs += 2 * (state.msrcDssTccUs + DssOverheadUs);
	}else if(state.msrc){
		budgetUs += state.msrcDssTccUs + MsrcOverheadUs;
	}

	if(state.preRange){
		budgetUs += state.preRangeUs + PreRangeOverheadUs;
	}

	return budgetUs;
}

VL53L0X::RangeStatus VL53L0X::decodeRangeStatus(uint8_t deviceRangeStatus){
	const DeviceError error = static_cast<DeviceError>((deviceRangeStatus & DeviceErrorMask) >> DeviceErrorShift);

	switch(error){
		case DeviceError::RangeComplete: {
			return RangeStatus::Valid;
		}
		case DeviceError::MsrcNoTarget: {
			return RangeStatus::SignalFail;
		}
		case DeviceError::Tcc:
		case DeviceError::MinClip: {
			return RangeStatus::MinRangeFail;
		}
		case DeviceError::RangePhaseCheck:
		case DeviceError::PhaseConsistency: {
			return RangeStatus::PhaseFail;
		}
		case DeviceError::VcselContinuityTestFailure:
		case DeviceError::VcselWatchdogTestFailure:
		case DeviceError::NoVhvValueFound: {
			return RangeStatus::HardwareFail;
		}
		default: {
			return RangeStatus::NoUpdate;
		}
	}
}

bool VL53L0X::init(){
	const uint8_t modelId = readReg(Register::IdentificationModelId);
	if(ioError != ESP_OK || modelId != ModelId){
		CMF_LOG(VL53L0X, LogLevel::Error, "Model ID mismatch: expected 0x%x, got 0x%x", ModelId, modelId);
		return false;
	}

	writeReg(Register::VhvConfigPadSclSdaExtsupHv, readReg(Register::VhvConfigPadSclSdaExtsupHv) | ExtsupHv2V8);
	writeReg(Register::InternalI2CMode, 0x00);

	beginInternalAccess();
	stopVariable = readReg(Register::InternalStopVariable);
	endInternalAccess();

	writeReg(Register::MsrcConfigControl, readReg(Register::MsrcConfigControl) | MsrcLimitChecksDisable);
	writeSignalRateLimit(SignalRateLimitDefaultMcps);
	writeReg(Register::SystemSequenceConfig, static_cast<uint8_t>(SequenceConfig::AllSteps));

	if(!setupRefSpads()){
		CMF_LOG(VL53L0X, LogLevel::Error, "Reference SPAD setup failed");
		return false;
	}

	writeTable(DefaultTuning);
	writeInterruptConfig(InterruptMode::NewSampleReady, InterruptPolarity::ActiveLow);

	const uint32_t budgetUs = readTimingBudget();
	writeReg(Register::SystemSequenceConfig, static_cast<uint8_t>(SequenceConfig::DefaultSteps));
	writeTimingBudget(budgetUs);

	if(!performRefCalibration(SequenceConfig::VhvCalibration) || !performRefCalibration(SequenceConfig::PhaseCalibration)){
		CMF_LOG(VL53L0X, LogLevel::Error, "Reference calibration failed");
		return false;
	}

	writeReg(Register::SystemSequenceConfig, static_cast<uint8_t>(SequenceConfig::DefaultSteps));

	return ioError == ESP_OK;
}

bool VL53L0X::setupRefSpads(){
	uint8_t info = 0;
	if(!readSpadInfo(info)){
		return false;
	}

	const uint8_t spadCount = info & SpadCountMask;
	const uint8_t firstSpad = (info & SpadApertureMask) != 0 ? RefSpadFirstAperture : 0;

	std::array<uint8_t, 6> spadMap = {};
	readMulti(Register::GlobalConfigSpadEnablesRef0, spadMap);

	writeReg(Register::PageSelect, 0x01);
	writeReg(Register::DynamicSpadRefEnStartOffset, 0x00);
	writeReg(Register::DynamicSpadNumRequestedRefSpad, RefSpadNumRequested);
	writeReg(Register::PageSelect, 0x00);
	writeReg(Register::GlobalConfigRefEnStartSelect, RefSpadStartSelect);

	uint8_t spadsEnabled = 0;

	for(uint8_t i = 0; i < RefSpadCount; i++){
		uint8_t& mapByte = spadMap[i / 8];
		const uint8_t spadBit = 1 << (i % 8);

		if(i < firstSpad || spadsEnabled == spadCount){
			mapByte &= ~spadBit;
		}else if((mapByte & spadBit) != 0){
			spadsEnabled++;
		}
	}

	writeMulti(Register::GlobalConfigSpadEnablesRef0, spadMap);

	return ioError == ESP_OK;
}

bool VL53L0X::readSpadInfo(uint8_t& info){
	beginInternalAccess();

	writeReg(Register::PageSelect, 0x06);
	writeReg(Register::InternalReadStrobe, readReg(Register::InternalReadStrobe) | SpadInfoEnable);
	writeReg(Register::PageSelect, 0x07);
	writeReg(Register::InternalReadEnable, 0x01);
	writeReg(Register::PowerManagementGo1PowerForce, 0x01);

	writeReg(Register::InternalReadAddress, SpadInfoAddress);
	writeReg(Register::InternalReadStrobe, 0x00);
	if(!waitForBits(Register::InternalReadStrobe, 0xFF, true)){
		return false;
	}

	writeReg(Register::InternalReadStrobe, 0x01);
	info = readReg(Register::InternalReadData);

	writeReg(Register::InternalReadEnable, 0x00);
	writeReg(Register::PageSelect, 0x06);
	writeReg(Register::InternalReadStrobe, readReg(Register::InternalReadStrobe) & ~SpadInfoEnable);
	writeReg(Register::PageSelect, 0x01);

	endInternalAccess();

	return ioError == ESP_OK;
}

bool VL53L0X::performRefCalibration(SequenceConfig calibration){
	uint8_t start = static_cast<uint8_t>(SysrangeMode::StartStop);
	if(calibration == SequenceConfig::VhvCalibration){
		start |= static_cast<uint8_t>(SysrangeMode::VhvInit);
	}

	writeReg(Register::SystemSequenceConfig, static_cast<uint8_t>(calibration));
	writeReg(Register::SysrangeStart, start);

	if(!waitForBits(Register::ResultInterruptStatus, InterruptStatusMask, true)){
		return false;
	}

	writeReg(Register::SystemInterruptClear, 0x01);
	writeReg(Register::SysrangeStart, static_cast<uint8_t>(SysrangeMode::SingleShot));

	return ioError == ESP_OK;
}

void VL53L0X::beginInternalAccess(){
	writeReg(Register::PowerManagementGo1PowerForce, 0x01);
	writeReg(Register::PageSelect, 0x01);
	writeReg(Register::InternalAccess, 0x00);
}

void VL53L0X::endInternalAccess(){
	writeReg(Register::InternalAccess, 0x01);
	writeReg(Register::PageSelect, 0x00);
	writeReg(Register::PowerManagementGo1PowerForce, 0x00);
}

void VL53L0X::restoreStopVariable(){
	beginInternalAccess();
	writeReg(Register::InternalStopVariable, stopVariable);
	endInternalAccess();
}

VL53L0X::SequenceState VL53L0X::readSequenceState(){
	const uint8_t config = readReg(Register::SystemSequenceConfig);

	SequenceState state = {};
	state.tcc = (config & static_cast<uint8_t>(SequenceStep::Tcc)) != 0;
	state.msrc = (config & static_cast<uint8_t>(SequenceStep::Msrc)) != 0;
	state.dss = (config & static_cast<uint8_t>(SequenceStep::Dss)) != 0;
	state.preRange = (config & static_cast<uint8_t>(SequenceStep::PreRange)) != 0;
	state.finalRange = (config & static_cast<uint8_t>(SequenceStep::FinalRange)) != 0;

	state.preRangeVcselPeriodPclks = readVcselPulsePeriod(VcselPeriodType::PreRange);
	state.finalRangeVcselPeriodPclks = readVcselPulsePeriod(VcselPeriodType::FinalRange);

	const uint32_t msrcDssTccMclks = readReg(Register::MsrcConfigTimeoutMacrop) + 1;
	state.msrcDssTccUs = mclksToMicroseconds(msrcDssTccMclks, state.preRangeVcselPeriodPclks);

	state.preRangeMclks = decodeTimeout(readReg16(Register::PreRangeConfigTimeoutMacropHi));
	state.preRangeUs = mclksToMicroseconds(state.preRangeMclks, state.preRangeVcselPeriodPclks);

	uint32_t finalRangeMclks = decodeTimeout(readReg16(Register::FinalRangeConfigTimeoutMacropHi));
	if(state.preRange){
		finalRangeMclks -= state.preRangeMclks;
	}
	state.finalRangeUs = mclksToMicroseconds(finalRangeMclks, state.finalRangeVcselPeriodPclks);

	return state;
}

uint16_t VL53L0X::readVcselPulsePeriod(VcselPeriodType type){
	const Register reg = (type == VcselPeriodType::PreRange) ? Register::PreRangeConfigVcselPeriod : Register::FinalRangeConfigVcselPeriod;
	return decodeVcselPeriod(readReg(reg));
}

bool VL53L0X::writePreRangePeriod(uint8_t periodPclks, const SequenceState& state){
	uint8_t validPhaseHigh = 0;

	switch(periodPclks){
		case 12: {
			validPhaseHigh = 0x18;
			break;
		}
		case 14: {
			validPhaseHigh = 0x30;
			break;
		}
		case 16: {
			validPhaseHigh = 0x40;
			break;
		}
		case 18: {
			validPhaseHigh = 0x50;
			break;
		}
		default: {
			return false;
		}
	}

	writeReg(Register::PreRangeConfigValidPhaseHigh, validPhaseHigh);
	writeReg(Register::PreRangeConfigValidPhaseLow, 0x08);
	writeReg(Register::PreRangeConfigVcselPeriod, encodeVcselPeriod(periodPclks));
	writeReg16(Register::PreRangeConfigTimeoutMacropHi, encodeTimeout(microsecondsToMclks(state.preRangeUs, periodPclks)));

	const uint32_t msrcMclks = microsecondsToMclks(state.msrcDssTccUs, periodPclks);
	writeReg(Register::MsrcConfigTimeoutMacrop, (msrcMclks > 256) ? 255 : (msrcMclks - 1));

	return true;
}

bool VL53L0X::writeFinalRangePeriod(uint8_t periodPclks, const SequenceState& state){
	uint8_t validPhaseHigh = 0;
	uint8_t phasecalTimeout = 0;
	uint8_t vcselWidth = 0x03;
	uint8_t phasecalLim = 0x20;

	switch(periodPclks){
		case 8: {
			validPhaseHigh = 0x10;
			phasecalTimeout = 0x0C;
			vcselWidth = 0x02;
			phasecalLim = 0x30;
			break;
		}
		case 10: {
			validPhaseHigh = 0x28;
			phasecalTimeout = 0x09;
			break;
		}
		case 12: {
			validPhaseHigh = 0x38;
			phasecalTimeout = 0x08;
			break;
		}
		case 14: {
			validPhaseHigh = 0x48;
			phasecalTimeout = 0x07;
			break;
		}
		default: {
			return false;
		}
	}

	writeReg(Register::FinalRangeConfigValidPhaseHigh, validPhaseHigh);
	writeReg(Register::FinalRangeConfigValidPhaseLow, 0x08);
	writeReg(Register::GlobalConfigVcselWidth, vcselWidth);
	writeReg(Register::AlgoPhasecalConfigTimeout, phasecalTimeout);
	writeReg(Register::PageSelect, 0x01);
	writeReg(Register::AlgoPhasecalLim, phasecalLim);
	writeReg(Register::PageSelect, 0x00);
	writeReg(Register::FinalRangeConfigVcselPeriod, encodeVcselPeriod(periodPclks));
	writeFinalRangeTimeout(state.finalRangeUs, periodPclks, state);

	return true;
}

void VL53L0X::writeFinalRangeTimeout(uint32_t timeoutUs, uint16_t vcselPeriodPclks, const SequenceState& state){
	uint32_t mclks = microsecondsToMclks(timeoutUs, vcselPeriodPclks);
	if(state.preRange){
		mclks += state.preRangeMclks;
	}

	writeReg16(Register::FinalRangeConfigTimeoutMacropHi, encodeTimeout(mclks));
}

uint32_t VL53L0X::readTimingBudget(){
	const SequenceState state = readSequenceState();

	measurementTimingBudgetUs = budgetBeforeFinalRangeUs(state);
	if(state.finalRange){
		measurementTimingBudgetUs += state.finalRangeUs + FinalRangeOverheadUs;
	}

	return measurementTimingBudgetUs;
}

bool VL53L0X::writeTimingBudget(uint32_t budgetUs){
	const SequenceState state = readSequenceState();
	if(!state.finalRange){
		return true;
	}

	const uint32_t usedUs = budgetBeforeFinalRangeUs(state) + FinalRangeOverheadUs;
	if(usedUs > budgetUs){
		return false;
	}

	writeFinalRangeTimeout(budgetUs - usedUs, state.finalRangeVcselPeriodPclks, state);
	measurementTimingBudgetUs = budgetUs;

	return true;
}

void VL53L0X::writeSignalRateLimit(float limitMcps){
	writeReg16(Register::FinalRangeConfigMinCountRateRtnLimit, limitMcps * SignalRateScale);
}

VL53L0X::Register VL53L0X::readyRegister() const{
	return (interruptMode == InterruptMode::NewSampleReady) ? Register::ResultInterruptStatus : Register::ResultRangeStatus;
}

uint8_t VL53L0X::readyMask() const{
	return (interruptMode == InterruptMode::NewSampleReady) ? InterruptStatusMask : RangeDataReadyMask;
}

bool VL53L0X::readMeasurement(Measurement& measurement){
	if(!waitForBits(readyRegister(), readyMask(), true)){
		return false;
	}

	std::array<uint8_t, 12> data = {};
	readMulti(Register::ResultRangeStatus, data);

	if(interruptMode == InterruptMode::NewSampleReady){
		clearInterruptStatus();
	}

	if(ioError != ESP_OK){
		return false;
	}

	measurement.status = decodeRangeStatus(data[0]);
	measurement.effectiveSpadCount = toUint16(data[2], data[3]) / SpadCountScale;
	measurement.signalRateMcps = toUint16(data[6], data[7]) / SignalRateScale;
	measurement.ambientRateMcps = toUint16(data[8], data[9]) / SignalRateScale;
	measurement.rangeMm = toUint16(data[10], data[11]);

	return true;
}

void VL53L0X::writeInterruptConfig(InterruptMode mode, InterruptPolarity polarity){
	writeReg(Register::SystemInterruptConfigGpio, static_cast<uint8_t>(mode));

	uint8_t mux = readReg(Register::GpioHvMuxActiveHigh) & ~InterruptPolarityHigh;
	if(polarity == InterruptPolarity::ActiveHigh){
		mux |= InterruptPolarityHigh;
	}
	writeReg(Register::GpioHvMuxActiveHigh, mux);

	interruptMode = mode;
	clearInterruptStatus();
}

bool VL53L0X::clearInterruptStatus(){
	for(uint8_t attempt = 0; attempt < InterruptClearAttempts; attempt++){
		writeReg(Register::SystemInterruptClear, 0x01);
		writeReg(Register::SystemInterruptClear, 0x00);

		if((readReg(Register::ResultInterruptStatus) & InterruptStatusMask) == 0){
			return true;
		}
	}

	return false;
}

uint16_t VL53L0X::readThreshold(Register reg){
	return (readReg16(reg) & ThresholdMask) << 1;
}

bool VL53L0X::thresholdTuningRequired(){
	if(interruptMode == InterruptMode::Disabled || interruptMode == InterruptMode::NewSampleReady){
		return false;
	}

	return readThreshold(Register::SystemThreshLow) > ThresholdTuningLimitMm || readThreshold(Register::SystemThreshHigh) > ThresholdTuningLimitMm;
}

bool VL53L0X::waitForBits(Register reg, uint8_t mask, bool set){
	const uint64_t start = millis();

	while(((readReg(reg) & mask) != 0) != set){
		if(ioError != ESP_OK || millis() - start > timeoutMs){
			return false;
		}

		vTaskDelay(1);
	}

	return ioError == ESP_OK;
}

void VL53L0X::recordError(esp_err_t err){
	if(err == ESP_OK || ioError != ESP_OK){
		return;
	}

	ioError = err;
	CMF_LOG(VL53L0X, LogLevel::Warning, "I2C transaction failed on address 0x%x: %s", address, esp_err_to_name(err));
}

uint8_t VL53L0X::readReg(Register reg){
	uint8_t value = 0;
	if(!dev){
		ioError = ESP_ERR_INVALID_STATE;
		return value;
	}

	recordError(dev->readRegister(static_cast<uint8_t>(reg), value));
	return value;
}

uint16_t VL53L0X::readReg16(Register reg){
	std::array<uint8_t, 2> data = {};
	readMulti(reg, data);
	return toUint16(data[0], data[1]);
}

void VL53L0X::readMulti(Register reg, std::span<uint8_t> data){
	if(!dev){
		ioError = ESP_ERR_INVALID_STATE;
		return;
	}

	recordError(dev->readRegister(static_cast<uint8_t>(reg), data));
}

void VL53L0X::writeReg(Register reg, uint8_t value){
	if(!dev){
		ioError = ESP_ERR_INVALID_STATE;
		return;
	}

	recordError(dev->writeRegister(static_cast<uint8_t>(reg), value));
}

void VL53L0X::writeReg16(Register reg, uint16_t value){
	const std::array<uint8_t, 2> data = { static_cast<uint8_t>(value >> 8), static_cast<uint8_t>(value) };
	writeMulti(reg, data);
}

void VL53L0X::writeReg32(Register reg, uint32_t value){
	const std::array<uint8_t, 4> data = { static_cast<uint8_t>(value >> 24), static_cast<uint8_t>(value >> 16), static_cast<uint8_t>(value >> 8), static_cast<uint8_t>(value) };
	writeMulti(reg, data);
}

void VL53L0X::writeMulti(Register reg, std::span<const uint8_t> data){
	if(!dev){
		ioError = ESP_ERR_INVALID_STATE;
		return;
	}

	recordError(dev->writeRegister(static_cast<uint8_t>(reg), data));
}

void VL53L0X::writeTable(std::span<const RegisterWrite> table){
	for(const RegisterWrite& write : table){
		writeReg(static_cast<Register>(write.reg), write.value);
	}
}
