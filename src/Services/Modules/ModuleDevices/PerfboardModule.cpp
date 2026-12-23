#include "PerfboardModule.h"
#include "Memory/ObjectMemory.h"
#include "Periphery/I2CMaster.h"
#include <driver/gpio.h>
#include <algorithm>

std::array<Modules::PinMode, Modules::BusPins::IOCount> PerfboardModule::PinModes(const Config& config){
	return {};
}

PerfboardModule::PerfboardModule(const Modules::BusPins& busPins, const Config& config) : ModuleDevice(ModuleType, busPins), config(config){
	if(busPins.subAddressPins[config.analogPin].inputDriver != nullptr){
		reader = newObject<ADCReader>(this, static_cast<gpio_num_t>(busPins.subAddressPins[config.analogPin].inputPort), AdcConfig, false);
	}

	configure(Pin::IO1, Mode::Input);
	configure(Pin::IO2, Mode::Input);
}

PerfboardModule::~PerfboardModule() noexcept{
	for(size_t index = 0; index < OutputCount; index++){
		const Modules::IOPin& ioPin = pins.subAddressPins[config.ioPins[index]];

		if(tone[index]){
			OutputPWM* pwm = getPWM(index);
			if(pwm != nullptr){
				pwm->setFreq(ioPin.outputPort, PwmFrequency);
			}
		}

		if(modes[index] == Mode::Output){
			if(ioPin.outputDriver != nullptr){
				ioPin.outputDriver->write(ioPin.outputPort, false);
			}
		}else if(modes[index] == Mode::InputPullup && ioPin.inputDriver != nullptr){
			gpio_set_pull_mode(static_cast<gpio_num_t>(ioPin.inputPort), GPIO_FLOATING);
		}
	}

	if(reader.isValid()){
		delete *reader;
	}
}

void PerfboardModule::configure(Pin pin, Mode mode){
	if(pin == Pin::IO6){
		return;
	}

	const size_t index = static_cast<size_t>(pin) - 1;
	const Modules::IOPin& ioPin = pins.subAddressPins[config.ioPins[index]];

	if(tone[index]){
		OutputPWM* pwm = getPWM(index);
		if(pwm != nullptr){
			pwm->setFreq(ioPin.outputPort, PwmFrequency);
		}
		tone[index] = false;
	}

	if(mode == Mode::Output){
		if(ioPin.outputDriver == nullptr){
			return;
		}

		modes[index] = mode;
		ioPin.outputDriver->registerOutput({ ioPin.outputPort });
		writeOutput(index, 0.0f);
		return;
	}

	if(ioPin.inputDriver == nullptr){
		return;
	}

	modes[index] = mode;

	const gpio_config_t cfg = {
			.pin_bit_mask = 1ULL << ioPin.inputPort,
			.mode = GPIO_MODE_INPUT,
			.pull_up_en = mode == Mode::InputPullup ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE,
			.pull_down_en = GPIO_PULLDOWN_DISABLE,
			.intr_type = GPIO_INTR_DISABLE
	};

	gpio_config(&cfg);
}

void PerfboardModule::writeDigital(Pin pin, bool high){
	if(pin == Pin::IO6){
		return;
	}

	writeOutput(static_cast<size_t>(pin) - 1, high ? 1.0f : 0.0f);
}

void PerfboardModule::writeLevel(Pin pin, uint8_t level){
	if(pin == Pin::IO6){
		return;
	}

	const size_t index = static_cast<size_t>(pin) - 1;

	OutputPWM* pwm = getPWM(index);
	if(pwm == nullptr){
		writeOutput(index, level >= LevelHighThreshold ? 1.0f : 0.0f);
		return;
	}

	if(tone[index]){
		pwm->setFreq(pins.subAddressPins[config.ioPins[index]].outputPort, PwmFrequency);
		tone[index] = false;
	}

	writeOutput(index, static_cast<float>(level) / static_cast<float>(LevelMax));
}

void PerfboardModule::writeFrequency(Pin pin, uint16_t frequency){
	if(pin == Pin::IO6 || frequency == 0){
		return;
	}

	const size_t index = static_cast<size_t>(pin) - 1;
	if(modes[index] != Mode::Output){
		return;
	}

	OutputPWM* pwm = getPWM(index);
	if(pwm == nullptr){
		return;
	}

	pwm->setFreq(pins.subAddressPins[config.ioPins[index]].outputPort, frequency);
	tone[index] = true;

	writeOutput(index, ToneDuty);
}

bool PerfboardModule::readDigital(Pin pin){
	if(pin == Pin::IO6){
		if(!reader.isValid()){
			return false;
		}

		return reader->sample() >= AdcHighThreshold;
	}

	const Modules::IOPin& ioPin = pins.subAddressPins[config.ioPins[static_cast<size_t>(pin) - 1]];
	if(ioPin.inputDriver == nullptr){
		return false;
	}

	return gpio_get_level(static_cast<gpio_num_t>(ioPin.inputPort)) != 0;
}

float PerfboardModule::readLevel(){
	if(!reader.isValid()){
		return 0.0f;
	}

	return std::clamp(reader->sample() * 100.0f / AdcMax, 0.0f, 100.0f);
}

bool PerfboardModule::transfer(uint8_t address, const uint8_t* tx, uint8_t txLength, uint8_t* rx, uint8_t rxLength){
	if(pins.i2c == nullptr){
		return false;
	}

	if(!device || deviceAddress != address){
		device.reset();

		if(pins.i2c->probe(address) != ESP_OK){
			return false;
		}

		device = pins.i2c->addDevice(address);
		deviceAddress = address;
	}

	if(!device){
		return false;
	}

	esp_err_t err = ESP_OK;
	if(txLength > 0 && rxLength > 0){
		err = device->write_read(tx, txLength, rx, rxLength, TransferTimeout);
	}else if(txLength > 0){
		err = device->write(tx, txLength, TransferTimeout);
	}else{
		err = device->read(rx, rxLength, TransferTimeout);
	}

	return err == ESP_OK;
}

OutputPWM* PerfboardModule::getPWM(size_t index) const{
	return cast<OutputPWM>(pins.subAddressPins[config.ioPins[index]].outputDriver);
}

void PerfboardModule::writeOutput(size_t index, float value){
	const Modules::IOPin& ioPin = pins.subAddressPins[config.ioPins[index]];
	if(ioPin.outputDriver == nullptr || modes[index] != Mode::Output){
		return;
	}

	const bool inverted = ioPin.outputDriver->isInverted(ioPin.outputPort);
	ioPin.outputDriver->write(ioPin.outputPort, inverted ? 1.0f - value : value);
}
