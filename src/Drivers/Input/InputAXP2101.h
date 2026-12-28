#ifndef CMF_INPUTAXP2101_H
#define CMF_INPUTAXP2101_H

#include "Object/Class.h"
#include "Drivers/Interface/InputDriver.h"
#include "Devices/AXP2101.h"

class InputAXP2101 : public InputDriver {
	GENERATED_BODY(InputAXP2101, InputDriver, CONSTRUCTOR_PACK(const std::vector<InputPinDef>&, AXP2101*))
public:
	static constexpr int PowerKey = 0;

	InputAXP2101() = default;
	InputAXP2101(const std::vector<InputPinDef>& inputs, AXP2101* axp2101);

private:
	static constexpr uint32_t PressMask = static_cast<uint32_t>(AXP2101::Interrupt::PowerKeyPress);
	static constexpr uint32_t ReleaseMask = static_cast<uint32_t>(AXP2101::Interrupt::PowerKeyRelease);

	void scan() noexcept override;

	void performRegister(const InputPinDef& input) noexcept override;

	StrongObjectPtr<AXP2101> axp2101;
};

#endif
