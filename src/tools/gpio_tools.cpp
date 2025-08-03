#include "tools/gpio_tools.h"
#include "config.h"

std::map<uint8_t, GPIOPin> GPIOTools::configuredPins;
const uint8_t GPIOTools::availablePins[] = USER_GPIO_PINS;
const size_t GPIOTools::numAvailablePins = NUM_USER_GPIO_PINS;
const uint8_t GPIOTools::pwmChannels[] = {0, 1, 2, 3, 4, 5, 6, 7};
std::map<uint8_t, uint8_t> GPIOTools::pinToChannel;
const double GPIOTools::pwmFrequency = 5000;
const uint8_t GPIOTools::pwmResolution = 8;

void GPIOTools::init() {
    // Initialize PWM channels
    for (int i = 0; i < 8; i++) {
        ledcSetup(i, pwmFrequency, pwmResolution);
    }
}

void GPIOTools::registerTools() {
    // Set pin mode tool
    JsonDocument modeParams;
    modeParams["pin"]["type"] = "integer";
    modeParams["pin"]["required"] = true;
    modeParams["mode"]["type"] = "string";
    modeParams["mode"]["required"] = true;
    modeParams["mode"]["enum"] = JsonArray();
    modeParams["mode"]["enum"].add("input");
    modeParams["mode"]["enum"].add("output");
    modeParams["mode"]["enum"].add("input_pullup");
    modeParams["mode"]["enum"].add("input_pulldown");
    modeParams["mode"]["enum"].add("analog_input");
    modeParams["mode"]["enum"].add("pwm_output");
    mcpServer.registerTool("gpio.pinMode", "Set GPIO pin mode", modeParams, setPinMode);
    
    // Digital write tool
    JsonDocument writeParams;
    writeParams["pin"]["type"] = "integer";
    writeParams["pin"]["required"] = true;
    writeParams["value"]["type"] = "boolean";
    writeParams["value"]["required"] = true;
    mcpServer.registerTool("gpio.digitalWrite", "Write digital value to pin", writeParams, digitalWrite);
    
    // Digital read tool
    JsonDocument readParams;
    readParams["pin"]["type"] = "integer";
    readParams["pin"]["required"] = true;
    mcpServer.registerTool("gpio.digitalRead", "Read digital value from pin", readParams, digitalRead);
    
    // Analog write tool (PWM)
    JsonDocument analogWriteParams;
    analogWriteParams["pin"]["type"] = "integer";
    analogWriteParams["pin"]["required"] = true;
    analogWriteParams["value"]["type"] = "integer";
    analogWriteParams["value"]["required"] = true;
    analogWriteParams["value"]["minimum"] = 0;
    analogWriteParams["value"]["maximum"] = 255;
    mcpServer.registerTool("gpio.analogWrite", "Write analog (PWM) value to pin", analogWriteParams, analogWrite);
    
    // Analog read tool
    JsonDocument analogReadParams;
    analogReadParams["pin"]["type"] = "integer";
    analogReadParams["pin"]["required"] = true;
    mcpServer.registerTool("gpio.analogRead", "Read analog value from pin", analogReadParams, analogRead);
    
    // Get pin info tool
    JsonDocument pinInfoParams;
    pinInfoParams["pin"]["type"] = "integer";
    pinInfoParams["pin"]["required"] = true;
    mcpServer.registerTool("gpio.getPinInfo", "Get information about a GPIO pin", pinInfoParams, getPinInfo);
    
    // List pins tool
    JsonDocument listParams;
    listParams["configured"]["type"] = "boolean";
    listParams["configured"]["default"] = false;
    mcpServer.registerTool("gpio.listPins", "List available GPIO pins", listParams, listPins);
    
    // Attach interrupt tool
    JsonDocument interruptParams;
    interruptParams["pin"]["type"] = "integer";
    interruptParams["pin"]["required"] = true;
    interruptParams["mode"]["type"] = "string";
    interruptParams["mode"]["required"] = true;
    interruptParams["mode"]["enum"] = JsonArray();
    interruptParams["mode"]["enum"].add("rising");
    interruptParams["mode"]["enum"].add("falling");
    interruptParams["mode"]["enum"].add("change");
    interruptParams["mode"]["enum"].add("low");
    interruptParams["mode"]["enum"].add("high");
    mcpServer.registerTool("gpio.attachInterrupt", "Attach interrupt to GPIO pin", interruptParams, attachInterrupt);
    
    // Detach interrupt tool
    JsonDocument detachParams;
    detachParams["pin"]["type"] = "integer";
    detachParams["pin"]["required"] = true;
    mcpServer.registerTool("gpio.detachInterrupt", "Detach interrupt from GPIO pin", detachParams, detachInterrupt);
    
    // Set PWM tool
    JsonDocument pwmParams;
    pwmParams["pin"]["type"] = "integer";
    pwmParams["pin"]["required"] = true;
    pwmParams["frequency"]["type"] = "number";
    pwmParams["frequency"]["default"] = 5000;
    pwmParams["dutyCycle"]["type"] = "number";
    pwmParams["dutyCycle"]["required"] = true;
    pwmParams["dutyCycle"]["minimum"] = 0;
    pwmParams["dutyCycle"]["maximum"] = 100;
    pwmParams["resolution"]["type"] = "integer";
    pwmParams["resolution"]["default"] = 8;
    pwmParams["resolution"]["minimum"] = 1;
    pwmParams["resolution"]["maximum"] = 16;
    mcpServer.registerTool("gpio.setPWM", "Set PWM output on pin", pwmParams, setPWM);
    
    // Tone tool
    JsonDocument toneParams;
    toneParams["pin"]["type"] = "integer";
    toneParams["pin"]["required"] = true;
    toneParams["frequency"]["type"] = "integer";
    toneParams["frequency"]["required"] = true;
    toneParams["duration"]["type"] = "integer";
    toneParams["duration"]["default"] = 0;
    toneParams["duration"]["description"] = "Duration in ms (0 = continuous)";
    mcpServer.registerTool("gpio.tone", "Generate tone on pin", toneParams, tone);
    
    // No tone tool
    JsonDocument noToneParams;
    noToneParams["pin"]["type"] = "integer";
    noToneParams["pin"]["required"] = true;
    mcpServer.registerTool("gpio.noTone", "Stop tone generation on pin", noToneParams, noTone);
    
    // Pulse in tool
    JsonDocument pulseParams;
    pulseParams["pin"]["type"] = "integer";
    pulseParams["pin"]["required"] = true;
    pulseParams["value"]["type"] = "boolean";
    pulseParams["value"]["required"] = true;
    pulseParams["timeout"]["type"] = "integer";
    pulseParams["timeout"]["default"] = 1000000;
    pulseParams["timeout"]["description"] = "Timeout in microseconds";
    mcpServer.registerTool("gpio.pulseIn", "Measure pulse duration on pin", pulseParams, pulseIn);
    
    // Set debounce tool
    JsonDocument debounceParams;
    debounceParams["pin"]["type"] = "integer";
    debounceParams["pin"]["required"] = true;
    debounceParams["delay"]["type"] = "integer";
    debounceParams["delay"]["required"] = true;
    debounceParams["delay"]["minimum"] = 0;
    debounceParams["delay"]["maximum"] = 1000;
    debounceParams["delay"]["description"] = "Debounce delay in milliseconds";
    mcpServer.registerTool("gpio.setDebounce", "Set debounce delay for pin", debounceParams, setDebounce);
}

void GPIOTools::loop() {
    // Check for debounced interrupts
    for (auto& pair : configuredPins) {
        GPIOPin& pin = pair.second;
        if (pin.interruptEnabled && pin.debounceDelay > 0) {
            unsigned long currentTime = millis();
            if (currentTime - pin.lastInterruptTime > pin.debounceDelay) {
                // Read current value and check if it has changed
                bool currentValue = ::digitalRead(pin.pin);
                if (currentValue != (pin.value > 0)) {
                    pin.value = currentValue ? 1 : 0;
                    
                    // Send notification
                    JsonDocument notification;
                    notification["pin"] = pin.pin;
                    notification["value"] = currentValue;
                    notification["time"] = currentTime;
                    mcpServer.broadcastNotification("gpio.interrupt", notification);
                }
            }
        }
    }
}

JsonDocument GPIOTools::setPinMode(const JsonDocument& params) {
    uint8_t pin = params["pin"];
    String modeStr = params["mode"];
    
    if (!isPinAvailable(pin)) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Pin not available or reserved";
        return result;
    }
    
    GPIOMode mode = getModeFromString(modeStr);
    
    // Configure pin
    GPIOPin& gpioPin = configuredPins[pin];
    gpioPin.pin = pin;
    gpioPin.mode = mode;
    gpioPin.value = 0;
    gpioPin.interruptEnabled = false;
    gpioPin.debounceDelay = 50; // Default debounce
    
    switch (mode) {
        case GPIO_INPUT:
            pinMode(pin, INPUT);
            break;
        case GPIO_OUTPUT:
            pinMode(pin, OUTPUT);
            break;
        case GPIO_INPUT_PULLUP:
            pinMode(pin, INPUT_PULLUP);
            break;
        case GPIO_INPUT_PULLDOWN:
            pinMode(pin, INPUT_PULLDOWN);
            break;
        case GPIO_ANALOG_INPUT:
            // No special setup needed for analog input on ESP32
            break;
        case GPIO_PWM_OUTPUT:
            // Assign PWM channel
            if (pinToChannel.find(pin) == pinToChannel.end()) {
                for (int i = 0; i < 8; i++) {
                    bool channelUsed = false;
                    for (auto& pair : pinToChannel) {
                        if (pair.second == i) {
                            channelUsed = true;
                            break;
                        }
                    }
                    if (!channelUsed) {
                        pinToChannel[pin] = i;
                        ledcAttachPin(pin, i);
                        break;
                    }
                }
            }
            break;
    }
    
    JsonDocument result;
    result["success"] = true;
    result["pin"] = pin;
    result["mode"] = modeStr;
    
    return result;
}

JsonDocument GPIOTools::digitalWrite(const JsonDocument& params) {
    uint8_t pin = params["pin"];
    bool value = params["value"];
    
    auto it = configuredPins.find(pin);
    if (it == configuredPins.end() || it->second.mode != GPIO_OUTPUT) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Pin not configured as output";
        return result;
    }
    
    ::digitalWrite(pin, value ? HIGH : LOW);
    it->second.value = value ? 1 : 0;
    
    JsonDocument result;
    result["success"] = true;
    result["pin"] = pin;
    result["value"] = value;
    
    return result;
}

JsonDocument GPIOTools::digitalRead(const JsonDocument& params) {
    uint8_t pin = params["pin"];
    
    auto it = configuredPins.find(pin);
    if (it == configuredPins.end() || 
        (it->second.mode != GPIO_INPUT && 
         it->second.mode != GPIO_INPUT_PULLUP && 
         it->second.mode != GPIO_INPUT_PULLDOWN)) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Pin not configured as input";
        return result;
    }
    
    bool value = ::digitalRead(pin);
    it->second.value = value ? 1 : 0;
    
    JsonDocument result;
    result["success"] = true;
    result["pin"] = pin;
    result["value"] = value;
    
    return result;
}

JsonDocument GPIOTools::analogWrite(const JsonDocument& params) {
    uint8_t pin = params["pin"];
    uint8_t value = params["value"];
    
    auto it = configuredPins.find(pin);
    if (it == configuredPins.end() || it->second.mode != GPIO_PWM_OUTPUT) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Pin not configured as PWM output";
        return result;
    }
    
    auto channelIt = pinToChannel.find(pin);
    if (channelIt != pinToChannel.end()) {
        ledcWrite(channelIt->second, value);
        it->second.value = value;
    }
    
    JsonDocument result;
    result["success"] = true;
    result["pin"] = pin;
    result["value"] = value;
    
    return result;
}

JsonDocument GPIOTools::analogRead(const JsonDocument& params) {
    uint8_t pin = params["pin"];
    
    // Check if pin is analog capable
    if (pin != 32 && pin != 33 && pin != 34 && pin != 35 && pin != 36 && pin != 39) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Pin does not support analog input";
        return result;
    }
    
    uint16_t value = ::analogRead(pin);
    
    auto it = configuredPins.find(pin);
    if (it != configuredPins.end()) {
        it->second.value = value;
    }
    
    JsonDocument result;
    result["success"] = true;
    result["pin"] = pin;
    result["value"] = value;
    result["voltage"] = (value * 3.3) / 4095.0;
    
    return result;
}

JsonDocument GPIOTools::getPinInfo(const JsonDocument& params) {
    uint8_t pin = params["pin"];
    
    JsonDocument result;
    result["pin"] = pin;
    result["available"] = isPinAvailable(pin);
    
    auto it = configuredPins.find(pin);
    if (it != configuredPins.end()) {
        result["configured"] = true;
        result["mode"] = getModeString(it->second.mode);
        result["value"] = it->second.value;
        result["interruptEnabled"] = it->second.interruptEnabled;
        result["debounceDelay"] = it->second.debounceDelay;
    } else {
        result["configured"] = false;
    }
    
    // Add capabilities
    result["capabilities"]["digital"] = true;
    result["capabilities"]["pwm"] = true;
    result["capabilities"]["analog"] = (pin == 32 || pin == 33 || pin == 34 || 
                                       pin == 35 || pin == 36 || pin == 39);
    
    return result;
}

JsonDocument GPIOTools::listPins(const JsonDocument& params) {
    bool configuredOnly = params["configured"] | false;
    
    JsonDocument result;
    JsonArray pins = result.createNestedArray("pins");
    
    if (configuredOnly) {
        for (auto& pair : configuredPins) {
            JsonObject pinObj = pins.createNestedObject();
            pinObj["pin"] = pair.first;
            pinObj["mode"] = getModeString(pair.second.mode);
            pinObj["value"] = pair.second.value;
            pinObj["interruptEnabled"] = pair.second.interruptEnabled;
        }
    } else {
        for (size_t i = 0; i < numAvailablePins; i++) {
            JsonObject pinObj = pins.createNestedObject();
            pinObj["pin"] = availablePins[i];
            
            auto it = configuredPins.find(availablePins[i]);
            if (it != configuredPins.end()) {
                pinObj["configured"] = true;
                pinObj["mode"] = getModeString(it->second.mode);
                pinObj["value"] = it->second.value;
            } else {
                pinObj["configured"] = false;
            }
        }
    }
    
    result["count"] = pins.size();
    
    return result;
}

JsonDocument GPIOTools::attachInterrupt(const JsonDocument& params) {
    uint8_t pin = params["pin"];
    String modeStr = params["mode"];
    
    auto it = configuredPins.find(pin);
    if (it == configuredPins.end() || 
        (it->second.mode != GPIO_INPUT && 
         it->second.mode != GPIO_INPUT_PULLUP && 
         it->second.mode != GPIO_INPUT_PULLDOWN)) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Pin not configured as input";
        return result;
    }
    
    int mode = RISING;
    if (modeStr == "falling") mode = FALLING;
    else if (modeStr == "change") mode = CHANGE;
    else if (modeStr == "low") mode = LOW;
    else if (modeStr == "high") mode = HIGH;
    
    it->second.interruptEnabled = true;
    setupInterruptHandler(pin);
    
    JsonDocument result;
    result["success"] = true;
    result["pin"] = pin;
    result["mode"] = modeStr;
    
    return result;
}

JsonDocument GPIOTools::detachInterrupt(const JsonDocument& params) {
    uint8_t pin = params["pin"];
    
    auto it = configuredPins.find(pin);
    if (it != configuredPins.end()) {
        it->second.interruptEnabled = false;
        detachInterrupt(digitalPinToInterrupt(pin));
    }
    
    JsonDocument result;
    result["success"] = true;
    result["pin"] = pin;
    
    return result;
}

JsonDocument GPIOTools::setPWM(const JsonDocument& params) {
    uint8_t pin = params["pin"];
    double frequency = params["frequency"] | 5000.0;
    double dutyCycle = params["dutyCycle"];
    uint8_t resolution = params["resolution"] | 8;
    
    auto it = configuredPins.find(pin);
    if (it == configuredPins.end() || it->second.mode != GPIO_PWM_OUTPUT) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Pin not configured as PWM output";
        return result;
    }
    
    auto channelIt = pinToChannel.find(pin);
    if (channelIt != pinToChannel.end()) {
        ledcSetup(channelIt->second, frequency, resolution);
        uint32_t dutyCycleValue = (pow(2, resolution) - 1) * (dutyCycle / 100.0);
        ledcWrite(channelIt->second, dutyCycleValue);
        it->second.value = dutyCycleValue;
    }
    
    JsonDocument result;
    result["success"] = true;
    result["pin"] = pin;
    result["frequency"] = frequency;
    result["dutyCycle"] = dutyCycle;
    result["resolution"] = resolution;
    
    return result;
}

JsonDocument GPIOTools::tone(const JsonDocument& params) {
    uint8_t pin = params["pin"];
    uint32_t frequency = params["frequency"];
    uint32_t duration = params["duration"] | 0;
    
    auto it = configuredPins.find(pin);
    if (it == configuredPins.end() || it->second.mode != GPIO_PWM_OUTPUT) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Pin not configured as PWM output";
        return result;
    }
    
    auto channelIt = pinToChannel.find(pin);
    if (channelIt != pinToChannel.end()) {
        ledcWriteTone(channelIt->second, frequency);
        
        if (duration > 0) {
            delay(duration);
            ledcWriteTone(channelIt->second, 0);
        }
    }
    
    JsonDocument result;
    result["success"] = true;
    result["pin"] = pin;
    result["frequency"] = frequency;
    result["duration"] = duration;
    
    return result;
}

JsonDocument GPIOTools::noTone(const JsonDocument& params) {
    uint8_t pin = params["pin"];
    
    auto channelIt = pinToChannel.find(pin);
    if (channelIt != pinToChannel.end()) {
        ledcWriteTone(channelIt->second, 0);
    }
    
    JsonDocument result;
    result["success"] = true;
    result["pin"] = pin;
    
    return result;
}

JsonDocument GPIOTools::pulseIn(const JsonDocument& params) {
    uint8_t pin = params["pin"];
    bool value = params["value"];
    unsigned long timeout = params["timeout"] | 1000000;
    
    auto it = configuredPins.find(pin);
    if (it == configuredPins.end() || 
        (it->second.mode != GPIO_INPUT && 
         it->second.mode != GPIO_INPUT_PULLUP && 
         it->second.mode != GPIO_INPUT_PULLDOWN)) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Pin not configured as input";
        return result;
    }
    
    unsigned long duration = ::pulseIn(pin, value ? HIGH : LOW, timeout);
    
    JsonDocument result;
    result["success"] = true;
    result["pin"] = pin;
    result["duration"] = duration;
    result["timedOut"] = (duration == 0);
    
    return result;
}

JsonDocument GPIOTools::setDebounce(const JsonDocument& params) {
    uint8_t pin = params["pin"];
    unsigned long delay = params["delay"];
    
    auto it = configuredPins.find(pin);
    if (it == configuredPins.end()) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Pin not configured";
        return result;
    }
    
    it->second.debounceDelay = delay;
    
    JsonDocument result;
    result["success"] = true;
    result["pin"] = pin;
    result["debounceDelay"] = delay;
    
    return result;
}

bool GPIOTools::isPinAvailable(uint8_t pin) {
    for (size_t i = 0; i < numAvailablePins; i++) {
        if (availablePins[i] == pin) {
            return true;
        }
    }
    return false;
}

String GPIOTools::getModeString(GPIOMode mode) {
    switch (mode) {
        case GPIO_INPUT: return "input";
        case GPIO_OUTPUT: return "output";
        case GPIO_INPUT_PULLUP: return "input_pullup";
        case GPIO_INPUT_PULLDOWN: return "input_pulldown";
        case GPIO_ANALOG_INPUT: return "analog_input";
        case GPIO_PWM_OUTPUT: return "pwm_output";
        default: return "unknown";
    }
}

GPIOMode GPIOTools::getModeFromString(const String& modeStr) {
    if (modeStr == "input") return GPIO_INPUT;
    if (modeStr == "output") return GPIO_OUTPUT;
    if (modeStr == "input_pullup") return GPIO_INPUT_PULLUP;
    if (modeStr == "input_pulldown") return GPIO_INPUT_PULLDOWN;
    if (modeStr == "analog_input") return GPIO_ANALOG_INPUT;
    if (modeStr == "pwm_output") return GPIO_PWM_OUTPUT;
    return GPIO_INPUT;
}

void GPIOTools::handleInterrupt(uint8_t pin) {
    auto it = configuredPins.find(pin);
    if (it != configuredPins.end() && it->second.interruptEnabled) {
        it->second.lastInterruptTime = millis();
        
        if (it->second.interruptCallback) {
            bool value = ::digitalRead(pin);
            it->second.interruptCallback(pin, value);
        }
    }
}

void IRAM_ATTR GPIOTools::interruptHandler0() { handleInterrupt(0); }
void IRAM_ATTR GPIOTools::interruptHandler1() { handleInterrupt(4); }
void IRAM_ATTR GPIOTools::interruptHandler2() { handleInterrupt(16); }
void IRAM_ATTR GPIOTools::interruptHandler3() { handleInterrupt(17); }
void IRAM_ATTR GPIOTools::interruptHandler4() { handleInterrupt(18); }

void GPIOTools::setupInterruptHandler(uint8_t pin) {
    // Map pins to interrupt handlers (simplified for demo)
    switch(pin) {
        case 0: attachInterrupt(digitalPinToInterrupt(pin), interruptHandler0, CHANGE); break;
        case 4: attachInterrupt(digitalPinToInterrupt(pin), interruptHandler1, CHANGE); break;
        case 16: attachInterrupt(digitalPinToInterrupt(pin), interruptHandler2, CHANGE); break;
        case 17: attachInterrupt(digitalPinToInterrupt(pin), interruptHandler3, CHANGE); break;
        case 18: attachInterrupt(digitalPinToInterrupt(pin), interruptHandler4, CHANGE); break;
        // Add more as needed
    }
}