#ifndef GPIO_TOOLS_H
#define GPIO_TOOLS_H

#include <Arduino.h>
#include "mcp_server.h"
#include <map>

enum GPIOMode {
    GPIO_INPUT,
    GPIO_OUTPUT,
    GPIO_INPUT_PULLUP,
    GPIO_INPUT_PULLDOWN,
    GPIO_ANALOG_INPUT,
    GPIO_PWM_OUTPUT
};

struct GPIOPin {
    uint8_t pin;
    GPIOMode mode;
    uint16_t value;
    bool interruptEnabled;
    std::function<void(uint8_t, bool)> interruptCallback;
    unsigned long lastInterruptTime;
    unsigned long debounceDelay;
};

class GPIOTools {
private:
    static std::map<uint8_t, GPIOPin> configuredPins;
    static const uint8_t availablePins[];
    static const size_t numAvailablePins;
    
    // PWM configuration
    static const uint8_t pwmChannels[];
    static std::map<uint8_t, uint8_t> pinToChannel;
    static const double pwmFrequency;
    static const uint8_t pwmResolution;
    
public:
    static void init();
    static void registerTools();
    static void loop();
    
    // Tool handlers
    static JsonDocument setPinMode(const JsonDocument& params);
    static JsonDocument digitalWrite(const JsonDocument& params);
    static JsonDocument digitalRead(const JsonDocument& params);
    static JsonDocument analogWrite(const JsonDocument& params);
    static JsonDocument analogRead(const JsonDocument& params);
    static JsonDocument getPinInfo(const JsonDocument& params);
    static JsonDocument listPins(const JsonDocument& params);
    static JsonDocument attachInterrupt(const JsonDocument& params);
    static JsonDocument detachInterrupt(const JsonDocument& params);
    static JsonDocument setPWM(const JsonDocument& params);
    static JsonDocument tone(const JsonDocument& params);
    static JsonDocument noTone(const JsonDocument& params);
    static JsonDocument pulseIn(const JsonDocument& params);
    static JsonDocument setDebounce(const JsonDocument& params);
    
    // Helper functions
    static bool isPinAvailable(uint8_t pin);
    static String getModeString(GPIOMode mode);
    static GPIOMode getModeFromString(const String& modeStr);
    static void handleInterrupt(uint8_t pin);
    
private:
    static void IRAM_ATTR interruptHandler0();
    static void IRAM_ATTR interruptHandler1();
    static void IRAM_ATTR interruptHandler2();
    static void IRAM_ATTR interruptHandler3();
    static void IRAM_ATTR interruptHandler4();
    static void setupInterruptHandler(uint8_t pin);
};

#endif // GPIO_TOOLS_H