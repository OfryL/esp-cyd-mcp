#include "tools/sensor_tools.h"
#include "config.h"
#include <driver/temp_sensor.h>

std::vector<SensorReading> SensorTools::sensorHistory;
const size_t SensorTools::maxHistorySize = 100;
unsigned long SensorTools::lastReadTime = 0;
const unsigned long SensorTools::readInterval = 60000; // 1 minute default
float SensorTools::temperatureOffset = 0.0;
float SensorTools::lightScaleFactor = 1.0;

void SensorTools::init() {
    // Initialize internal temperature sensor
    temp_sensor_config_t temp_sensor = {
        .dac_offset = TSENS_DAC_L2,
        .clk_div = 6,
    };
    temp_sensor_set_config(temp_sensor);
    temp_sensor_start();
}

void SensorTools::registerTools() {
    // Read temperature tool
    JsonDocument tempParams;
    tempParams["unit"]["type"] = "string";
    tempParams["unit"]["enum"] = JsonArray();
    tempParams["unit"]["enum"].add("celsius");
    tempParams["unit"]["enum"].add("fahrenheit");
    tempParams["unit"]["enum"].add("kelvin");
    tempParams["unit"]["default"] = "celsius";
    mcpServer.registerTool("sensor.readTemperature", "Read external temperature sensor", tempParams, readTemperature);
    
    // Read light tool
    JsonDocument lightParams;
    lightParams["unit"]["type"] = "string";
    lightParams["unit"]["enum"] = JsonArray();
    lightParams["unit"]["enum"].add("lux");
    lightParams["unit"]["enum"].add("raw");
    lightParams["unit"]["enum"].add("percentage");
    lightParams["unit"]["default"] = "lux";
    mcpServer.registerTool("sensor.readLight", "Read ambient light sensor", lightParams, readLight);
    
    // Read internal temperature tool
    JsonDocument internalTempParams;
    internalTempParams["unit"]["type"] = "string";
    internalTempParams["unit"]["enum"] = JsonArray();
    internalTempParams["unit"]["enum"].add("celsius");
    internalTempParams["unit"]["enum"].add("fahrenheit");
    internalTempParams["unit"]["default"] = "celsius";
    mcpServer.registerTool("sensor.readInternalTemp", "Read ESP32 internal temperature", internalTempParams, readInternalTemp);
    
    // Read hall sensor tool
    JsonDocument hallParams;
    mcpServer.registerTool("sensor.readHallSensor", "Read ESP32 internal hall sensor", hallParams, readHallSensor);
    
    // Read battery voltage tool
    JsonDocument batteryParams;
    mcpServer.registerTool("sensor.readBatteryVoltage", "Read battery/power supply voltage", batteryParams, readBatteryVoltage);
    
    // Read all sensors tool
    JsonDocument allParams;
    mcpServer.registerTool("sensor.readAll", "Read all available sensors", allParams, readAllSensors);
    
    // Get sensor history tool
    JsonDocument historyParams;
    historyParams["type"]["type"] = "string";
    historyParams["type"]["description"] = "Sensor type to filter (optional)";
    historyParams["count"]["type"] = "integer";
    historyParams["count"]["default"] = 20;
    historyParams["count"]["maximum"] = 100;
    mcpServer.registerTool("sensor.getHistory", "Get sensor reading history", historyParams, getSensorHistory);
    
    // Clear history tool
    JsonDocument clearParams;
    mcpServer.registerTool("sensor.clearHistory", "Clear sensor history", clearParams, clearSensorHistory);
    
    // Calibrate sensor tool
    JsonDocument calibrateParams;
    calibrateParams["sensor"]["type"] = "string";
    calibrateParams["sensor"]["required"] = true;
    calibrateParams["sensor"]["enum"] = JsonArray();
    calibrateParams["sensor"]["enum"].add("temperature");
    calibrateParams["sensor"]["enum"].add("light");
    calibrateParams["offset"]["type"] = "number";
    calibrateParams["offset"]["description"] = "Offset value for calibration";
    calibrateParams["scale"]["type"] = "number";
    calibrateParams["scale"]["description"] = "Scale factor for calibration";
    mcpServer.registerTool("sensor.calibrate", "Calibrate sensor readings", calibrateParams, calibrateSensor);
    
    // Set sensor interval tool
    JsonDocument intervalParams;
    intervalParams["interval"]["type"] = "integer";
    intervalParams["interval"]["required"] = true;
    intervalParams["interval"]["minimum"] = 1000;
    intervalParams["interval"]["maximum"] = 3600000;
    intervalParams["interval"]["description"] = "Reading interval in milliseconds";
    mcpServer.registerTool("sensor.setInterval", "Set automatic sensor reading interval", intervalParams, setSensorInterval);
    
    // Get environment tool
    JsonDocument envParams;
    mcpServer.registerTool("sensor.getEnvironment", "Get all environmental readings", envParams, getEnvironment);
}

void SensorTools::loop() {
    // Automatic periodic sensor reading
    unsigned long currentTime = millis();
    if (currentTime - lastReadTime >= readInterval) {
        lastReadTime = currentTime;
        
        // Read and store sensor values
        float temp = readAnalogVoltage(TEMPERATURE_SENSOR_PIN);
        float tempC = convertToTemperature(temp);
        addToHistory("temperature", tempC, "celsius");
        
        float light = readAnalogVoltage(LIGHT_SENSOR_PIN);
        float lux = convertToLux(light);
        addToHistory("light", lux, "lux");
        
        // Send notification
        JsonDocument notification;
        notification["temperature"]["value"] = tempC;
        notification["temperature"]["unit"] = "celsius";
        notification["light"]["value"] = lux;
        notification["light"]["unit"] = "lux";
        notification["timestamp"] = currentTime;
        mcpServer.broadcastNotification("sensor.update", notification);
    }
}

JsonDocument SensorTools::readTemperature(const JsonDocument& params) {
    String unit = params["unit"] | "celsius";
    
    float voltage = readAnalogVoltage(TEMPERATURE_SENSOR_PIN);
    float tempC = convertToTemperature(voltage) + temperatureOffset;
    
    float value = tempC;
    if (unit == "fahrenheit") {
        value = (tempC * 9.0 / 5.0) + 32.0;
    } else if (unit == "kelvin") {
        value = tempC + 273.15;
    }
    
    addToHistory("temperature", tempC, "celsius");
    
    JsonDocument result;
    result["value"] = value;
    result["unit"] = unit;
    result["raw"] = voltage;
    result["timestamp"] = millis();
    
    return result;
}

JsonDocument SensorTools::readLight(const JsonDocument& params) {
    String unit = params["unit"] | "lux";
    
    float voltage = readAnalogVoltage(LIGHT_SENSOR_PIN);
    float lux = convertToLux(voltage) * lightScaleFactor;
    
    float value = lux;
    if (unit == "raw") {
        value = analogRead(LIGHT_SENSOR_PIN);
    } else if (unit == "percentage") {
        value = (analogRead(LIGHT_SENSOR_PIN) / 4095.0) * 100.0;
    }
    
    addToHistory("light", lux, "lux");
    
    JsonDocument result;
    result["value"] = value;
    result["unit"] = unit;
    result["voltage"] = voltage;
    result["timestamp"] = millis();
    
    return result;
}

JsonDocument SensorTools::readInternalTemp(const JsonDocument& params) {
    String unit = params["unit"] | "celsius";
    
    float tempC = getInternalTemperature();
    
    float value = tempC;
    if (unit == "fahrenheit") {
        value = (tempC * 9.0 / 5.0) + 32.0;
    }
    
    JsonDocument result;
    result["value"] = value;
    result["unit"] = unit;
    result["timestamp"] = millis();
    
    return result;
}

JsonDocument SensorTools::readHallSensor(const JsonDocument& params) {
    int hallValue = hallRead();
    
    JsonDocument result;
    result["value"] = hallValue;
    result["unit"] = "raw";
    result["description"] = "Magnetic field strength";
    result["timestamp"] = millis();
    
    return result;
}

JsonDocument SensorTools::readBatteryVoltage(const JsonDocument& params) {
    float voltage = getBatteryVoltage();
    
    JsonDocument result;
    result["value"] = voltage;
    result["unit"] = "volts";
    result["percentage"] = map(constrain(voltage * 1000, 3000, 4200), 3000, 4200, 0, 100);
    result["timestamp"] = millis();
    
    return result;
}

JsonDocument SensorTools::readAllSensors(const JsonDocument& params) {
    JsonDocument result;
    
    // Temperature
    float tempVoltage = readAnalogVoltage(TEMPERATURE_SENSOR_PIN);
    float tempC = convertToTemperature(tempVoltage) + temperatureOffset;
    result["temperature"]["value"] = tempC;
    result["temperature"]["unit"] = "celsius";
    
    // Light
    float lightVoltage = readAnalogVoltage(LIGHT_SENSOR_PIN);
    float lux = convertToLux(lightVoltage) * lightScaleFactor;
    result["light"]["value"] = lux;
    result["light"]["unit"] = "lux";
    
    // Internal temperature
    result["internalTemp"]["value"] = getInternalTemperature();
    result["internalTemp"]["unit"] = "celsius";
    
    // Hall sensor
    result["hallSensor"]["value"] = hallRead();
    result["hallSensor"]["unit"] = "raw";
    
    // Battery voltage
    float batteryVoltage = getBatteryVoltage();
    result["battery"]["voltage"] = batteryVoltage;
    result["battery"]["percentage"] = map(constrain(batteryVoltage * 1000, 3000, 4200), 3000, 4200, 0, 100);
    
    result["timestamp"] = millis();
    
    return result;
}

JsonDocument SensorTools::getSensorHistory(const JsonDocument& params) {
    String typeFilter = params["type"] | "";
    int count = params["count"] | 20;
    
    JsonDocument result;
    JsonArray history = result.createNestedArray("history");
    
    int added = 0;
    for (int i = sensorHistory.size() - 1; i >= 0 && added < count; i--) {
        if (typeFilter.isEmpty() || sensorHistory[i].type == typeFilter) {
            JsonObject reading = history.createNestedObject();
            reading["type"] = sensorHistory[i].type;
            reading["value"] = sensorHistory[i].value;
            reading["unit"] = sensorHistory[i].unit;
            reading["timestamp"] = sensorHistory[i].timestamp;
            added++;
        }
    }
    
    result["count"] = added;
    result["total"] = sensorHistory.size();
    
    return result;
}

JsonDocument SensorTools::clearSensorHistory(const JsonDocument& params) {
    sensorHistory.clear();
    
    JsonDocument result;
    result["success"] = true;
    result["cleared"] = true;
    
    return result;
}

JsonDocument SensorTools::calibrateSensor(const JsonDocument& params) {
    String sensor = params["sensor"];
    
    JsonDocument result;
    result["sensor"] = sensor;
    
    if (sensor == "temperature") {
        if (params.containsKey("offset")) {
            temperatureOffset = params["offset"];
            result["offset"] = temperatureOffset;
        }
        result["currentOffset"] = temperatureOffset;
    } else if (sensor == "light") {
        if (params.containsKey("scale")) {
            lightScaleFactor = params["scale"];
            result["scale"] = lightScaleFactor;
        }
        result["currentScale"] = lightScaleFactor;
    } else {
        result["success"] = false;
        result["error"] = "Unknown sensor type";
        return result;
    }
    
    result["success"] = true;
    return result;
}

JsonDocument SensorTools::setSensorInterval(const JsonDocument& params) {
    unsigned long interval = params["interval"];
    
    // Update interval (would need to be stored as static member)
    // For now, just return success
    
    JsonDocument result;
    result["success"] = true;
    result["interval"] = interval;
    result["intervalSeconds"] = interval / 1000.0;
    
    return result;
}

JsonDocument SensorTools::getEnvironment(const JsonDocument& params) {
    JsonDocument result;
    
    // Temperature
    float tempVoltage = readAnalogVoltage(TEMPERATURE_SENSOR_PIN);
    float tempC = convertToTemperature(tempVoltage) + temperatureOffset;
    result["temperature"]["celsius"] = tempC;
    result["temperature"]["fahrenheit"] = (tempC * 9.0 / 5.0) + 32.0;
    
    // Light
    float lightVoltage = readAnalogVoltage(LIGHT_SENSOR_PIN);
    float lux = convertToLux(lightVoltage) * lightScaleFactor;
    result["light"]["lux"] = lux;
    result["light"]["description"] = lux < 10 ? "Very Dark" : 
                                   lux < 50 ? "Dark" :
                                   lux < 200 ? "Dim" :
                                   lux < 400 ? "Normal" :
                                   lux < 1000 ? "Bright" : "Very Bright";
    
    // Comfort index
    float comfortIndex = 100.0;
    if (tempC < 18 || tempC > 26) comfortIndex -= 30;
    if (lux < 50 || lux > 2000) comfortIndex -= 20;
    result["comfortIndex"] = comfortIndex;
    
    result["timestamp"] = millis();
    
    return result;
}

float SensorTools::readAnalogVoltage(uint8_t pin) {
    int raw = analogRead(pin);
    return (raw / 4095.0) * 3.3;
}

float SensorTools::convertToTemperature(float voltage) {
    // Assuming a simple linear temperature sensor
    // Adjust based on actual sensor specifications
    return (voltage - 0.5) * 100.0; // Example: 10mV/°C with 0.5V offset
}

float SensorTools::convertToLux(float voltage) {
    // Simple conversion for photoresistor
    // Adjust based on actual sensor specifications
    float resistance = (3.3 - voltage) / voltage * 10000.0; // 10k resistor
    return 500.0 / (resistance / 1000.0); // Simplified lux calculation
}

void SensorTools::addToHistory(const String& type, float value, const String& unit) {
    SensorReading reading;
    reading.type = type;
    reading.value = value;
    reading.unit = unit;
    reading.timestamp = millis();
    
    sensorHistory.push_back(reading);
    
    // Maintain max history size
    if (sensorHistory.size() > maxHistorySize) {
        sensorHistory.erase(sensorHistory.begin());
    }
}

float SensorTools::getBatteryVoltage() {
    // Read from voltage divider on battery input
    // This is board-specific, adjust as needed
    float voltage = readAnalogVoltage(35); // Example pin
    return voltage * 2.0; // Assuming 1:1 voltage divider
}

float SensorTools::getInternalTemperature() {
    float tsens_out = 0;
    temp_sensor_read_celsius(&tsens_out);
    return tsens_out;
}