#include "OutputWS2812B.h"
#include <algorithm>

OutputWS2812B::OutputWS2812B(const std::vector<OutputPinDef>& outputs, WS2812B* strip, bool autoPush) : OutputDriver(outputs), strip(strip), autoPush(autoPush){

}

std::array<OutputPin, 3> OutputWS2812B::pixel(uint32_t index) noexcept{
	return { OutputPin{ this, port(index, Channel::Red) }, OutputPin{ this, port(index, Channel::Green) }, OutputPin{ this, port(index, Channel::Blue) } };
}

void OutputWS2812B::send() noexcept{
	if(!strip.isValid()){
		return;
	}

	strip->push();
}

void OutputWS2812B::performWrite(int port, float value) noexcept{
	if(!strip.isValid()){
		CMF_LOG(CMF, LogLevel::Warning, "Output port %d has no WS2812B strip", port);
		return;
	}

	if(port < 0 || (uint32_t) port / ChannelsPerPixel >= strip->getCount()){
		CMF_LOG(CMF, LogLevel::Warning, "Output port %d is outside of the WS2812B strip", port);
		return;
	}

	const uint32_t pixel = (uint32_t) port / ChannelsPerPixel;
	const int channel = (int) ((uint32_t) port % ChannelsPerPixel);
	const uint8_t level = (uint8_t) (std::clamp(value, 0.0f, 1.0f) * 255.0f);

	std::lock_guard<std::mutex> lock(mutex);

	WS2812B::Color color = strip->getPixel(pixel);
	color[channel] = level;
	strip->setPixel(pixel, color);

	if(autoPush){
		strip->push();
	}
}
