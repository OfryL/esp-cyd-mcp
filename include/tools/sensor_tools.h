#ifndef SENSOR_TOOLS_H
#define SENSOR_TOOLS_H

#include <Arduino.h>
#include "mcp_server.h"
#include <vector>

struct SensorReading {
    String type;
    float value;
    String unit;
    unsigned long timestamp;
};

class SensorTools {
private:
    static std::vector<SensorReading> sensorHistory;
    static const size_t maxHistorySize;
    static unsigned long lastReadTime;
    static const unsigned long readInterval;
    
    // Calibration values
    static float temperatureOffset;
    static float lightScaleFactor;
    
public:
    static void init();
    static void registerTools();
    static void loop();
    
    // Tool handlers
    static JsonDocument readTemperature(const JsonDocument& params);
    static JsonDocument readLight(const JsonDocument& params);
    static JsonDocument readInternalTemp(const JsonDocument& params);
    static JsonDocument readHallSensor(const JsonDocument& params);
    static JsonDocument readBatteryVoltage(const JsonDocument& params);
    static JsonDocument readAllSensors(const JsonDocument& params);
    static JsonDocument getSensorHistory(const JsonDocument& params);
    static JsonDocument clearSensorHistory(const JsonDocument& params);
    static JsonDocument calibrateSensor(const JsonDocument& params);
    static JsonDocument setSensorInterval(const JsonDocument& params);
    static JsonDocument getEnvironment(const JsonDocument& params);
    
    // Helper functions
    static float readAnalogVoltage(uint8_t pin);
    static float convertToTemperature(float voltage);
    static float convertToLux(float voltage);
    static void addToHistory(const String& type, float value, const String& unit);
    static float getBatteryVoltage();
    static float getInternalTemperature();
};

#endif // SENSOR_TOOLS_H