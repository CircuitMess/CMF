#include "InputAXP2101.h"

InputAXP2101::InputAXP2101(const std::vector<InputPinDef>& inputs, AXP2101* axp2101) : Super(inputs), axp2101(axp2101){

}

void InputAXP2101::scan() noexcept{
	const uint32_t flags = axp2101->getInterruptStatus(PressMask | ReleaseMask);
	if(flags == 0){
		return;
	}

	axp2101->clearInterrupts(flags);

	const bool pressed = flags == PressMask;

	forEachInput([this, pressed](const InputPinDef& input){
		getStates()[input.port] = pressed;
	});
}

void InputAXP2101::performRegister(const InputPinDef& input) noexcept{
	getStates()[input.port] = false;
	axp2101->clearInterrupts(PressMask | ReleaseMask);
	axp2101->enableInterrupts(PressMask | ReleaseMask);
}
