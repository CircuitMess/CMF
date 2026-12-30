#include "Audio.h"
#include <utility>

DEFINE_LOG(Audio)

Audio::Audio(StrongObjectPtr<I2S> i2s, OutputPin enablePin, bool internalStack) : Audio(std::move(i2s), internalStack){
	this->enablePin = enablePin;
}

Audio::Audio(StrongObjectPtr<I2S> i2s, bool internalStack) :
		Super(CONFIG_CMF_AUDIO_TICK_INTERVAL / portTICK_PERIOD_MS, CONFIG_CMF_AUDIO_STACK_SIZE, CONFIG_CMF_AUDIO_THREAD_PRIORITY, CONFIG_CMF_AUDIO_CPU_CORE, internalStack), i2s(std::move(i2s)){
	tickSemaphore = xSemaphoreCreateBinary();
	xSemaphoreTake(tickSemaphore, 0);

	playSemaphore = xSemaphoreCreateBinary();
	xSemaphoreGive(playSemaphore);

	waitersMutex = xSemaphoreCreateMutex();

	if(enablePin){
		enablePin->driver->write(enablePin->port, true);
	}
}

Audio::~Audio(){
	stop();

	if(enablePin){
		enablePin->driver->write(enablePin->port, false);
	}
}

uint32_t Audio::play(AudioGenerator* generator, std::unique_ptr<AudioSource> source){
	if(!enabled){
		return 0;
	}

	if(playing){
		internalStop();
	}else{
		OnAudioStatusChanged.broadcast(true);
	}

	if(enablePin){
		enablePin->driver->write(enablePin->port, true);
	}

	generator->open(std::move(source));
	this->currentGenerator = generator;

	const uint32_t id = lastPlaybackId.fetch_add(1) + 1;
	currentPlaybackId = id;

	playing = true;
	if(xSemaphoreTake(playSemaphore, 0) == pdFALSE){
		CMF_LOG(Audio, LogLevel::Warning, "play semaphore shouldn't be taken!");
	}

	xSemaphoreGive(tickSemaphore);

	return id;
}

uint32_t Audio::play(std::span<GenSourcePair> sources){
	if(sources.empty()){
		CMF_LOG(Audio, LogLevel::Warning, "Received empty sources span");
		return 0;
	}
	if(sources.size() == 1){
		return play(sources[0].first, std::move(sources[0].second));
	}

	if(!enabled){
		return 0;
	}

	if(playing){
		internalStop();
	}else{
		OnAudioStatusChanged.broadcast(true);
	}

	if(enablePin){
		enablePin->driver->write(enablePin->port, true);
	}

	auto pair = std::move(sources[0]);


	this->currentGenerator = pair.first;
	currentGenerator->open(std::move(pair.second));

	const uint32_t count = static_cast<uint32_t>(sources.size());
	const uint32_t lastId = lastPlaybackId.fetch_add(count) + count;
	currentPlaybackId = lastId - count + 1;

	playing = true;
	if(xSemaphoreTake(playSemaphore, 0) == pdFALSE){
		CMF_LOG(Audio, LogLevel::Warning, "play semaphore shouldn't be taken!");
	}

	for(int i = 1; i < sources.size(); i++){
		sourceQueue.push(std::move(sources[i]));
	}

	xSemaphoreGive(tickSemaphore);

	return lastId;
}

uint32_t Audio::enqueue(AudioGenerator* generator, std::unique_ptr<AudioSource> source){
	if(!playing){
		return play(generator, std::move(source));
	}

	if(xSemaphoreTake(tickSemaphore, portMAX_DELAY) != pdTRUE){
		CMF_LOG(Audio, LogLevel::Warning, "Couldn't take lock before queueing!");
		return 0;
	}

	//Also check after lock was taken just in case we locked after the final tick()
	if(!playing){
		xSemaphoreGive(tickSemaphore);
		return play(generator, std::move(source));
	}

	sourceQueue.emplace(generator, std::move(source));
	const uint32_t id = lastPlaybackId.fetch_add(1) + 1;

	xSemaphoreGive(tickSemaphore);

	return id;
}

uint32_t Audio::enqueue(std::span<std::pair<AudioGenerator*, std::unique_ptr<AudioSource>>> sources){
	if(sources.empty()){
		CMF_LOG(Audio, LogLevel::Warning, "Received empty sources span");
		return 0;
	}
	if(sources.size() == 1){
		return enqueue(sources[0].first, std::move(sources[0].second));
	}

	if(!playing){
		return play(sources);
	}

	if(xSemaphoreTake(tickSemaphore, portMAX_DELAY) != pdTRUE){
		CMF_LOG(Audio, LogLevel::Warning, "Couldn't take lock before queueing!");
		return 0;
	}

	//Also check after tick lock was taken just in case we locked after the final tick
	if(!playing){
		xSemaphoreGive(tickSemaphore);
		return play(sources);
	}

	for(int i = 0; i < sources.size(); i++){
		sourceQueue.push(std::move(sources[i]));
	}

	const uint32_t count = static_cast<uint32_t>(sources.size());
	const uint32_t lastId = lastPlaybackId.fetch_add(count) + count;

	xSemaphoreGive(tickSemaphore);

	return lastId;
}

void Audio::stop(){
	if(playing){
		OnAudioStatusChanged.broadcast(false);
	}
	internalStop();
}

void Audio::tick(float deltaTime) noexcept{
	Super::tick(deltaTime);

	if(!xSemaphoreTake(tickSemaphore, portMAX_DELAY)){
		CMF_LOG(Audio, LogLevel::Warning, "tick: failed to take tickSemaphore");
		return;
	}

	if(!playing){
		return;
	}

	const size_t bytesToTransfer = currentGenerator->getData((uint8_t*)dataBuf.data(), BufSize * sizeof(int16_t));

	CMF_LOG(Audio, LogLevel::Debug, "audio tick bytes: %d", bytesToTransfer);

	if(bytesToTransfer == 0){
		if(sourceQueue.empty()){
			CMF_LOG(Audio, LogLevel::Info, "SourceQueue empty, stopping");
			xSemaphoreGive(tickSemaphore);
			stop();
			return;
		}

		CMF_LOG(Audio, LogLevel::Info, "Popping next source/gen from queue");

		auto pair = std::move(sourceQueue.front());
		sourceQueue.pop();

		if(currentGenerator != pair.first){
			currentGenerator->close();
		}

		this->currentGenerator = pair.first;
		currentGenerator->open(std::move(pair.second));
		currentPlaybackId++;
		notifyWaiters();
	}

	if(gain != 1.0f){
		for(auto& sample : dataBuf){
			sample = (int16_t)(sample * gain);
		}
	}

	i2s->write(reinterpret_cast<uint8_t*>(dataBuf.data()), bytesToTransfer);

	xSemaphoreGive(tickSemaphore);
}

void Audio::internalStop(){
	if(!enabled || !playing){
		return;
	}

	if(!xSemaphoreTake(tickSemaphore, portMAX_DELAY)){
		CMF_LOG(Audio, LogLevel::Warning, "internalStop: failed to take tickSemaphore");
		return;
	}

	if(enablePin){
		enablePin->driver->write(enablePin->port, false);
	}
	currentGenerator->close();
	while(!sourceQueue.empty()){
		sourceQueue.pop();
	}
	playing = false;
	xSemaphoreGive(playSemaphore);
	notifyWaiters();
}

void Audio::notifyWaiters(){
	xSemaphoreTake(waitersMutex, portMAX_DELAY);

	for(Waiter* waiter : waiters){
		if(!isPlaying(waiter->id)){
			xSemaphoreGive(waiter->semaphore);
		}
	}

	xSemaphoreGive(waitersMutex);
}

void Audio::setEnabled(bool enabled){
	Audio::enabled = enabled;
	if(enabled) return;

	stop();
}

bool Audio::isEnabled() const{
	return enabled;
}

void Audio::setGain(float gain){
	this->gain = gain;
}

bool Audio::isPlaying() const{
	return playing;
}

bool Audio::isPlaying(uint32_t id) const{
	return id != 0 && playing && id >= currentPlaybackId && id <= lastPlaybackId;
}

bool Audio::waitEnd(TickType_t ticks, int64_t id){
	if(id < 0){
		if(xSemaphoreTake(playSemaphore, ticks) != pdTRUE){
			return false;
		}

		xSemaphoreGive(playSemaphore);
		return true;
	}

	StaticSemaphore_t semaphoreBuffer;
	Waiter waiter = { static_cast<uint32_t>(id), xSemaphoreCreateBinaryStatic(&semaphoreBuffer) };

	xSemaphoreTake(waitersMutex, portMAX_DELAY);
	const bool waiting = isPlaying(waiter.id);
	if(waiting){
		waiters.push_back(&waiter);
	}
	xSemaphoreGive(waitersMutex);

	if(waiting){
		xSemaphoreTake(waiter.semaphore, ticks);

		xSemaphoreTake(waitersMutex, portMAX_DELAY);
		std::erase(waiters, &waiter);
		xSemaphoreGive(waitersMutex);
	}

	vSemaphoreDelete(waiter.semaphore);

	return !isPlaying(waiter.id);
}
