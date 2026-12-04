#ifndef CMF_WS2812B_H
#define CMF_WS2812B_H

#include "Object/Class.h"
#include "Object/Object.h"
#include <driver/gpio.h>
#include <driver/rmt_tx.h>
#include <driver/rmt_encoder.h>
#include <glm.hpp>
#include <mutex>
#include <span>
#include <vector>

class WS2812B : public Object {
public:
	struct Config;
	GENERATED_BODY(WS2812B, Object, CONSTRUCTOR_PACK(gpio_num_t, uint32_t, WS2812B::Config))

public:
	using Color = glm::vec<3, uint8_t>;

	enum class ColorOrder : uint8_t {
		RGB, RBG, GRB, GBR, BRG, BGR
	};

	struct Timing {
		uint32_t bit0HighNs = 300;
		uint32_t bit0LowNs = 750;
		uint32_t bit1HighNs = 700;
		uint32_t bit1LowNs = 700;
		uint32_t resetUs = 300;
	};

	struct Config {
		ColorOrder order = ColorOrder::GRB;
		Timing timing = {};
		float brightness = 1.0f;
		bool invertOutput = false;
	};

public:
	WS2812B();
	WS2812B(gpio_num_t pin, uint32_t count);
	WS2812B(gpio_num_t pin, uint32_t count, Config config);
	virtual ~WS2812B() override;

	bool isReady() const;
	uint32_t getCount() const;

	void setPixel(uint32_t index, Color color);
	void setPixels(uint32_t first, std::span<const Color> colors);
	void fill(Color color);
	void fill(uint32_t first, uint32_t length, Color color);
	void clear();
	Color getPixel(uint32_t index) const;

	void setBrightness(float brightness);
	float getBrightness() const;

	bool isDirty() const;
	bool push(bool force = false);

private:
	struct Encoder {
		rmt_encoder_t base;
		rmt_encoder_handle_t bytesEncoder;
		rmt_encoder_handle_t copyEncoder;
		int state;
		rmt_symbol_word_t resetCode;
	};

	static constexpr int StateData = 0;
	static constexpr int StateReset = 1;

	static constexpr uint32_t Resolution = 10000000;
	static constexpr size_t BlockSymbols = 64;
	static constexpr size_t QueueDepth = 4;
	static constexpr uint16_t MaxSymbolTicks = 0x7FFF;
	static constexpr int TransmitTimeoutMs = 1000;
	static constexpr uint8_t ChannelsPerPixel = 3;

	static constexpr uint8_t OrderMap[6][3] = {
			{ 0, 1, 2 },
			{ 0, 2, 1 },
			{ 1, 0, 2 },
			{ 1, 2, 0 },
			{ 2, 0, 1 },
			{ 2, 1, 0 }
	};

	const uint32_t count;
	const Config config;
	std::vector<Color> pixels;
	std::vector<uint8_t> frame;
	float brightness = 1.0f;
	bool dirty = true;
	bool ready = false;

	rmt_channel_handle_t channel = nullptr;
	rmt_encoder_handle_t encoder = nullptr;
	rmt_transmit_config_t transmitConfig = {};

	mutable std::mutex mutex;

	static uint16_t toTicks(uint64_t ns);
	static rmt_encoder_handle_t createEncoder(const Timing& timing);

	RMT_ENCODER_FUNC_ATTR static size_t encode(rmt_encoder_t* base, rmt_channel_handle_t txChannel, const void* data, size_t size, rmt_encode_state_t* state);
	static esp_err_t resetEncoder(rmt_encoder_t* base);
	static esp_err_t deleteEncoder(rmt_encoder_t* base);
};

#endif
