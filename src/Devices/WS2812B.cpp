#include "WS2812B.h"
#include "Log/Log.h"
#include <algorithm>
#include <new>

DEFINE_LOG(WS2812B)

WS2812B::WS2812B() : WS2812B(GPIO_NUM_NC, 0, Config()){

}

WS2812B::WS2812B(gpio_num_t pin, uint32_t count) : WS2812B(pin, count, Config()){

}

WS2812B::WS2812B(gpio_num_t pin, uint32_t count, Config config) : count(count), config(config), pixels(count, Color(0, 0, 0)), frame((size_t) count * ChannelsPerPixel, 0), brightness(std::clamp(config.brightness, 0.0f, 1.0f)){
	if(pin == GPIO_NUM_NC || count == 0){
		CMF_LOG(WS2812B, LogLevel::Error, "WS2812B constructed without a pin or pixels (pin=%d, count=%lu), instance is unusable", (int) pin, (unsigned long) count);
		return;
	}

	rmt_tx_channel_config_t channelConfig = {};
	channelConfig.gpio_num = pin;
	channelConfig.clk_src = RMT_CLK_SRC_DEFAULT;
	channelConfig.resolution_hz = Resolution;
	channelConfig.mem_block_symbols = BlockSymbols;
	channelConfig.trans_queue_depth = QueueDepth;
	channelConfig.flags.invert_out = config.invertOutput;

	esp_err_t err = rmt_new_tx_channel(&channelConfig, &channel);
	if(err != ESP_OK){
		CMF_LOG(WS2812B, LogLevel::Error, "RMT channel creation failed: %s", esp_err_to_name(err));
		channel = nullptr;
		return;
	}

	encoder = createEncoder(config.timing);
	if(encoder == nullptr){
		CMF_LOG(WS2812B, LogLevel::Error, "RMT encoder creation failed");
		return;
	}

	err = rmt_enable(channel);
	if(err != ESP_OK){
		CMF_LOG(WS2812B, LogLevel::Error, "RMT channel enable failed: %s", esp_err_to_name(err));
		return;
	}

	ready = true;
	push(true);
}

WS2812B::~WS2812B(){
	if(ready){
		rmt_disable(channel);
	}

	if(encoder != nullptr){
		rmt_del_encoder(encoder);
	}

	if(channel != nullptr){
		rmt_del_channel(channel);
	}
}

bool WS2812B::isReady() const{
	return ready;
}

uint32_t WS2812B::getCount() const{
	return count;
}

void WS2812B::setPixel(uint32_t index, Color color){
	std::lock_guard<std::mutex> lock(mutex);

	if(index >= count || pixels[index] == color){
		return;
	}

	pixels[index] = color;
	dirty = true;
}

void WS2812B::setPixels(uint32_t first, std::span<const Color> colors){
	std::lock_guard<std::mutex> lock(mutex);

	if(first >= count || colors.empty()){
		return;
	}

	const size_t length = std::min(colors.size(), (size_t) (count - first));
	std::copy_n(colors.begin(), length, pixels.begin() + first);
	dirty = true;
}

void WS2812B::fill(Color color){
	fill(0, count, color);
}

void WS2812B::fill(uint32_t first, uint32_t length, Color color){
	std::lock_guard<std::mutex> lock(mutex);

	if(first >= count || length == 0){
		return;
	}

	const uint32_t clamped = std::min(length, count - first);
	std::fill_n(pixels.begin() + first, clamped, color);
	dirty = true;
}

void WS2812B::clear(){
	fill(Color(0, 0, 0));
}

WS2812B::Color WS2812B::getPixel(uint32_t index) const{
	std::lock_guard<std::mutex> lock(mutex);

	if(index >= count){
		return Color(0, 0, 0);
	}

	return pixels[index];
}

void WS2812B::setBrightness(float brightness){
	std::lock_guard<std::mutex> lock(mutex);

	const float clamped = std::clamp(brightness, 0.0f, 1.0f);
	if(clamped == this->brightness){
		return;
	}

	this->brightness = clamped;
	dirty = true;
}

float WS2812B::getBrightness() const{
	std::lock_guard<std::mutex> lock(mutex);
	return brightness;
}

bool WS2812B::isDirty() const{
	std::lock_guard<std::mutex> lock(mutex);
	return dirty;
}

bool WS2812B::push(bool force){
	std::lock_guard<std::mutex> lock(mutex);

	if(!ready){
		return false;
	}

	if(!dirty && !force){
		return true;
	}

	const uint32_t scale = (uint32_t) (brightness * 255.0f);
	const uint8_t* order = OrderMap[(uint8_t) config.order];

	for(uint32_t i = 0; i < count; i++){
		const Color& pixel = pixels[i];
		for(uint8_t component = 0; component < ChannelsPerPixel; component++){
			frame[(size_t) i * ChannelsPerPixel + component] = (uint8_t) ((uint32_t) pixel[order[component]] * scale / 255);
		}
	}

	esp_err_t err = rmt_transmit(channel, encoder, frame.data(), frame.size(), &transmitConfig);
	if(err != ESP_OK){
		CMF_LOG(WS2812B, LogLevel::Warning, "RMT transmit failed: %s", esp_err_to_name(err));
		return false;
	}

	err = rmt_tx_wait_all_done(channel, TransmitTimeoutMs);
	if(err != ESP_OK){
		CMF_LOG(WS2812B, LogLevel::Warning, "RMT transmit did not finish: %s", esp_err_to_name(err));
		return false;
	}

	dirty = false;
	return true;
}

uint16_t WS2812B::toTicks(uint64_t ns){
	const uint64_t ticks = ns * Resolution / 1000000000ULL;
	return (uint16_t) std::clamp<uint64_t>(ticks, 1, MaxSymbolTicks);
}

rmt_encoder_handle_t WS2812B::createEncoder(const Timing& timing){
	rmt_bytes_encoder_config_t bytesConfig = {};
	bytesConfig.bit0.duration0 = toTicks(timing.bit0HighNs);
	bytesConfig.bit0.level0 = 1;
	bytesConfig.bit0.duration1 = toTicks(timing.bit0LowNs);
	bytesConfig.bit0.level1 = 0;
	bytesConfig.bit1.duration0 = toTicks(timing.bit1HighNs);
	bytesConfig.bit1.level0 = 1;
	bytesConfig.bit1.duration1 = toTicks(timing.bit1LowNs);
	bytesConfig.bit1.level1 = 0;
	bytesConfig.flags.msb_first = 1;

	Encoder* strip = new(std::nothrow) Encoder();
	if(strip == nullptr){
		return nullptr;
	}

	strip->base.encode = encode;
	strip->base.reset = resetEncoder;
	strip->base.del = deleteEncoder;
	strip->state = StateData;

	if(rmt_new_bytes_encoder(&bytesConfig, &strip->bytesEncoder) != ESP_OK){
		delete strip;
		return nullptr;
	}

	rmt_copy_encoder_config_t copyConfig = {};
	if(rmt_new_copy_encoder(&copyConfig, &strip->copyEncoder) != ESP_OK){
		rmt_del_encoder(strip->bytesEncoder);
		delete strip;
		return nullptr;
	}

	const uint16_t resetTicks = toTicks((uint64_t) timing.resetUs * 1000 / 2);
	strip->resetCode.duration0 = resetTicks;
	strip->resetCode.level0 = 0;
	strip->resetCode.duration1 = resetTicks;
	strip->resetCode.level1 = 0;

	return &strip->base;
}

size_t WS2812B::encode(rmt_encoder_t* base, rmt_channel_handle_t txChannel, const void* data, size_t size, rmt_encode_state_t* state){
	Encoder* strip = reinterpret_cast<Encoder*>(base);
	rmt_encode_state_t session = RMT_ENCODING_RESET;
	int result = RMT_ENCODING_RESET;
	size_t symbols = 0;

	if(strip->state == StateData){
		symbols += strip->bytesEncoder->encode(strip->bytesEncoder, txChannel, data, size, &session);

		if(session & RMT_ENCODING_COMPLETE){
			strip->state = StateReset;
		}

		if(session & RMT_ENCODING_MEM_FULL){
			*state = RMT_ENCODING_MEM_FULL;
			return symbols;
		}
	}

	if(strip->state == StateReset){
		symbols += strip->copyEncoder->encode(strip->copyEncoder, txChannel, &strip->resetCode, sizeof(strip->resetCode), &session);

		if(session & RMT_ENCODING_COMPLETE){
			strip->state = StateData;
			result |= RMT_ENCODING_COMPLETE;
		}

		if(session & RMT_ENCODING_MEM_FULL){
			result |= RMT_ENCODING_MEM_FULL;
		}
	}

	*state = static_cast<rmt_encode_state_t>(result);
	return symbols;
}

esp_err_t WS2812B::resetEncoder(rmt_encoder_t* base){
	Encoder* strip = reinterpret_cast<Encoder*>(base);
	rmt_encoder_reset(strip->bytesEncoder);
	rmt_encoder_reset(strip->copyEncoder);
	strip->state = StateData;
	return ESP_OK;
}

esp_err_t WS2812B::deleteEncoder(rmt_encoder_t* base){
	Encoder* strip = reinterpret_cast<Encoder*>(base);
	rmt_del_encoder(strip->bytesEncoder);
	rmt_del_encoder(strip->copyEncoder);
	delete strip;
	return ESP_OK;
}
