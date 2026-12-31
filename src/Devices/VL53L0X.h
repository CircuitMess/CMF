#ifndef CMF_VL53L0X_H
#define CMF_VL53L0X_H

#include "Object/Class.h"
#include "Object/Object.h"
#include "Periphery/I2CMaster.h"
#include "Periphery/I2CDevice.h"
#include <esp_err.h>
#include <array>
#include <memory>
#include <mutex>
#include <span>

/**
 * Time-of-Flight ranging sensor, up to 2 m.
 * https://www.st.com/en/imaging-and-photonics-solutions/vl53l0x.html
 */
class VL53L0X : public Object {
	GENERATED_BODY(VL53L0X, Object, CONSTRUCTOR_PACK(I2CMaster*, uint8_t))

public:
	static constexpr uint8_t DefaultAddress = 0x29;
	static constexpr uint32_t DefaultTimeoutMs = 500;

	enum class RangeStatus : uint8_t {
		Valid,
		SignalFail,
		MinRangeFail,
		PhaseFail,
		HardwareFail,
		NoUpdate
	};

	struct Measurement {
		uint16_t rangeMm;
		float signalRateMcps;
		float ambientRateMcps;
		float effectiveSpadCount;
		RangeStatus status;
	};

	enum class VcselPeriodType : uint8_t {
		PreRange,
		FinalRange
	};

	enum class InterruptMode : uint8_t {
		Disabled = 0x00,
		LevelLow = 0x01,
		LevelHigh = 0x02,
		OutOfWindow = 0x03,
		NewSampleReady = 0x04
	};

	enum class InterruptPolarity : uint8_t {
		ActiveLow,
		ActiveHigh
	};

	explicit VL53L0X(I2CMaster* i2c = nullptr, uint8_t addr = DefaultAddress);

	uint8_t getAddress() const;

	void setTimeout(uint32_t ms);
	uint32_t getTimeout() const;

	bool setSignalRateLimit(float limitMcps);
	float getSignalRateLimit();

	bool setMeasurementTimingBudget(uint32_t budgetUs);
	uint32_t getMeasurementTimingBudget();

	bool setVcselPulsePeriod(VcselPeriodType type, uint8_t periodPclks);
	uint8_t getVcselPulsePeriod(VcselPeriodType type);

	bool readSingle(Measurement& measurement);

	bool startContinuous(uint32_t periodMs = 0);
	bool stopContinuous();
	bool isMeasurementReady();
	bool readContinuous(Measurement& measurement);

	bool setInterruptConfig(InterruptMode mode, InterruptPolarity polarity = InterruptPolarity::ActiveLow);
	bool setInterruptThresholds(uint16_t lowMm, uint16_t highMm);
	bool getInterruptThresholds(uint16_t& lowMm, uint16_t& highMm);
	bool isInterruptPending();
	bool clearInterrupt();

private:
	enum class Register : uint8_t {
		SysrangeStart = 0x00,
		SystemSequenceConfig = 0x01,
		SystemIntermeasurementPeriod = 0x04,
		SystemRangeConfig = 0x09,
		SystemInterruptConfigGpio = 0x0A,
		SystemInterruptClear = 0x0B,
		SystemThreshHigh = 0x0C,
		SystemThreshLow = 0x0E,
		ResultInterruptStatus = 0x13,
		ResultRangeStatus = 0x14,
		CrosstalkCompensationPeakRateMcps = 0x20,
		PreRangeConfigMinSnr = 0x27,
		AlgoPartToPartRangeOffsetMm = 0x28,
		AlgoPhasecalLim = 0x30,
		AlgoPhasecalConfigTimeout = 0x30,
		GlobalConfigVcselWidth = 0x32,
		HistogramConfigInitialPhaseSelect = 0x33,
		FinalRangeConfigMinCountRateRtnLimit = 0x44,
		MsrcConfigTimeoutMacrop = 0x46,
		FinalRangeConfigValidPhaseLow = 0x47,
		FinalRangeConfigValidPhaseHigh = 0x48,
		DynamicSpadNumRequestedRefSpad = 0x4E,
		DynamicSpadRefEnStartOffset = 0x4F,
		PreRangeConfigVcselPeriod = 0x50,
		PreRangeConfigTimeoutMacropHi = 0x51,
		PreRangeConfigTimeoutMacropLo = 0x52,
		HistogramConfigReadoutCtrl = 0x55,
		PreRangeConfigValidPhaseLow = 0x56,
		PreRangeConfigValidPhaseHigh = 0x57,
		MsrcConfigControl = 0x60,
		PreRangeConfigSigmaThreshHi = 0x61,
		PreRangeConfigSigmaThreshLo = 0x62,
		PreRangeMinCountRateRtnLimit = 0x64,
		FinalRangeConfigMinSnr = 0x67,
		FinalRangeConfigVcselPeriod = 0x70,
		FinalRangeConfigTimeoutMacropHi = 0x71,
		FinalRangeConfigTimeoutMacropLo = 0x72,
		PowerManagementGo1PowerForce = 0x80,
		SystemHistogramBin = 0x81,
		GpioHvMuxActiveHigh = 0x84,
		VhvConfigPadSclSdaExtsupHv = 0x89,
		I2CSlaveDeviceAddress = 0x8A,
		GlobalConfigSpadEnablesRef0 = 0xB0,
		GlobalConfigSpadEnablesRef1 = 0xB1,
		GlobalConfigSpadEnablesRef2 = 0xB2,
		GlobalConfigSpadEnablesRef3 = 0xB3,
		GlobalConfigSpadEnablesRef4 = 0xB4,
		GlobalConfigSpadEnablesRef5 = 0xB5,
		GlobalConfigRefEnStartSelect = 0xB6,
		ResultPeakSignalRateRef = 0xB6,
		ResultCoreAmbientWindowEventsRtn = 0xBC,
		SoftResetGo2SoftResetN = 0xBF,
		IdentificationModelId = 0xC0,
		ResultCoreRangingTotalEventsRtn = 0xC0,
		IdentificationRevisionId = 0xC2,
		ResultCoreAmbientWindowEventsRef = 0xD0,
		ResultCoreRangingTotalEventsRef = 0xD4,
		OscCalibrateVal = 0xF8,
		InternalAccess = 0x00,
		InternalThresholdTuning = 0x70,
		InternalReadEnable = 0x81,
		InternalReadStrobe = 0x83,
		InternalI2CMode = 0x88,
		InternalStopVariable = 0x91,
		InternalReadData = 0x92,
		InternalReadAddress = 0x94,
		PageSelect = 0xFF
	};

	enum class SequenceStep : uint8_t {
		Msrc = 0x04,
		Dss = 0x08,
		Tcc = 0x10,
		PreRange = 0x40,
		FinalRange = 0x80
	};

	enum class SequenceConfig : uint8_t {
		VhvCalibration = 0x01,
		PhaseCalibration = 0x02,
		DefaultSteps = 0xE8,
		AllSteps = 0xFF
	};

	enum class SysrangeMode : uint8_t {
		SingleShot = 0x00,
		StartStop = 0x01,
		BackToBack = 0x02,
		Timed = 0x04,
		VhvInit = 0x40
	};

	enum class DeviceError : uint8_t {
		None = 0,
		VcselContinuityTestFailure = 1,
		VcselWatchdogTestFailure = 2,
		NoVhvValueFound = 3,
		MsrcNoTarget = 4,
		SnrCheck = 5,
		RangePhaseCheck = 6,
		SigmaThresholdCheck = 7,
		Tcc = 8,
		PhaseConsistency = 9,
		MinClip = 10,
		RangeComplete = 11,
		AlgoUnderflow = 12,
		AlgoOverflow = 13,
		RangeIgnoreThreshold = 14
	};

	struct RegisterWrite {
		uint8_t reg;
		uint8_t value;
	};

	struct SequenceState {
		bool tcc;
		bool msrc;
		bool dss;
		bool preRange;
		bool finalRange;
		uint16_t preRangeVcselPeriodPclks;
		uint16_t finalRangeVcselPeriodPclks;
		uint32_t preRangeMclks;
		uint32_t msrcDssTccUs;
		uint32_t preRangeUs;
		uint32_t finalRangeUs;
	};

	static constexpr uint8_t ModelId = 0xEE;
	static constexpr uint8_t ExtsupHv2V8 = 0x01;
	static constexpr uint8_t MsrcLimitChecksDisable = 0x12;
	static constexpr uint8_t SpadInfoAddress = 0x6B;
	static constexpr uint8_t SpadInfoEnable = 0x04;
	static constexpr uint8_t SpadCountMask = 0x7F;
	static constexpr uint8_t SpadApertureMask = 0x80;
	static constexpr uint8_t RefSpadCount = 48;
	static constexpr uint8_t RefSpadFirstAperture = 12;
	static constexpr uint8_t RefSpadNumRequested = 0x2C;
	static constexpr uint8_t RefSpadStartSelect = 0xB4;
	static constexpr uint8_t InterruptStatusMask = 0x07;
	static constexpr uint8_t InterruptPolarityHigh = 0x10;
	static constexpr uint8_t InterruptClearAttempts = 3;
	static constexpr uint8_t RangeDataReadyMask = 0x01;
	static constexpr uint8_t DeviceErrorMask = 0x78;
	static constexpr uint8_t DeviceErrorShift = 3;
	static constexpr uint16_t ThresholdMask = 0x0FFF;
	static constexpr uint16_t ThresholdMaxMm = 8190;
	static constexpr uint16_t ThresholdTuningLimitMm = 255;
	static constexpr float SignalRateLimitDefaultMcps = 0.25f;
	static constexpr float SignalRateLimitMaxMcps = 511.99f;
	static constexpr float SignalRateScale = 128.0f;
	static constexpr float SpadCountScale = 256.0f;
	static constexpr uint32_t MacroPeriodVclks = 2304;
	static constexpr uint32_t PllPeriodPs = 1655;
	static constexpr uint32_t StartOverheadUs = 1910;
	static constexpr uint32_t EndOverheadUs = 960;
	static constexpr uint32_t MsrcOverheadUs = 660;
	static constexpr uint32_t TccOverheadUs = 590;
	static constexpr uint32_t DssOverheadUs = 690;
	static constexpr uint32_t PreRangeOverheadUs = 660;
	static constexpr uint32_t FinalRangeOverheadUs = 550;

	static const std::array<RegisterWrite, 80> DefaultTuning;
	static const std::array<RegisterWrite, 145> ThresholdTuning;

	std::unique_ptr<I2CDevice> dev;
	std::mutex mutex;
	const uint8_t address;
	uint8_t stopVariable = 0;
	uint32_t measurementTimingBudgetUs = 0;
	uint32_t timeoutMs = DefaultTimeoutMs;
	InterruptMode interruptMode = InterruptMode::NewSampleReady;
	esp_err_t ioError = ESP_OK;

	static uint16_t toUint16(uint8_t msb, uint8_t lsb);
	static uint8_t encodeVcselPeriod(uint8_t periodPclks);
	static uint16_t decodeVcselPeriod(uint8_t value);
	static uint16_t encodeTimeout(uint32_t mclks);
	static uint32_t decodeTimeout(uint16_t value);
	static uint32_t macroPeriodNs(uint16_t vcselPeriodPclks);
	static uint32_t mclksToMicroseconds(uint32_t mclks, uint16_t vcselPeriodPclks);
	static uint32_t microsecondsToMclks(uint32_t us, uint16_t vcselPeriodPclks);
	static uint32_t budgetBeforeFinalRangeUs(const SequenceState& state);
	static RangeStatus decodeRangeStatus(uint8_t deviceRangeStatus);

	bool init();
	bool setupRefSpads();
	bool readSpadInfo(uint8_t& info);
	bool performRefCalibration(SequenceConfig calibration);
	void beginInternalAccess();
	void endInternalAccess();
	void restoreStopVariable();

	SequenceState readSequenceState();
	uint16_t readVcselPulsePeriod(VcselPeriodType type);
	bool writePreRangePeriod(uint8_t periodPclks, const SequenceState& state);
	bool writeFinalRangePeriod(uint8_t periodPclks, const SequenceState& state);
	void writeFinalRangeTimeout(uint32_t timeoutUs, uint16_t vcselPeriodPclks, const SequenceState& state);
	uint32_t readTimingBudget();
	bool writeTimingBudget(uint32_t budgetUs);
	void writeSignalRateLimit(float limitMcps);

	Register readyRegister() const;
	uint8_t readyMask() const;
	bool readMeasurement(Measurement& measurement);

	void writeInterruptConfig(InterruptMode mode, InterruptPolarity polarity);
	bool clearInterruptStatus();
	uint16_t readThreshold(Register reg);
	bool thresholdTuningRequired();

	bool waitForBits(Register reg, uint8_t mask, bool set);
	void recordError(esp_err_t err);

	uint8_t readReg(Register reg);
	uint16_t readReg16(Register reg);
	void readMulti(Register reg, std::span<uint8_t> data);

	void writeReg(Register reg, uint8_t value);
	void writeReg16(Register reg, uint16_t value);
	void writeReg32(Register reg, uint32_t value);
	void writeMulti(Register reg, std::span<const uint8_t> data);
	void writeTable(std::span<const RegisterWrite> table);
};

#endif
