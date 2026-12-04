#ifndef CMF_OUTPUTWS2812B_H
#define CMF_OUTPUTWS2812B_H

#include "Object/Class.h"
#include "Drivers/Interface/OutputDriver.h"
#include "Devices/WS2812B.h"
#include <array>
#include <mutex>

class OutputWS2812B : public OutputDriver {
public:
	GENERATED_BODY(OutputWS2812B, OutputDriver, CONSTRUCTOR_PACK(const std::vector<OutputPinDef>&, WS2812B*, bool));

public:
	enum class Channel : uint8_t {
		Red, Green, Blue
	};

	OutputWS2812B() = default;
	OutputWS2812B(const std::vector<OutputPinDef>& outputs, WS2812B* strip, bool autoPush = true);

	static constexpr int port(uint32_t pixel, Channel channel) noexcept{
		return (int) (pixel * ChannelsPerPixel) + (int) channel;
	}

	std::array<OutputPin, 3> pixel(uint32_t index) noexcept;

	virtual void send() noexcept override;

private:
	static constexpr uint32_t ChannelsPerPixel = 3;

	StrongObjectPtr<WS2812B> strip;
	bool autoPush = true;
	std::mutex mutex;

	void performWrite(int port, float value) noexcept override;
};

#endif
