#include "tools/touch_tools.h"
#include "config.h"
#include <SPIFFS.h>

XPT2046_Touchscreen TouchTools::touchscreen(TOUCH_CS, TOUCH_IRQ);
TouchCalibration TouchTools::calibration = {1.0, 1.0, 0, 0, false};
TouchPoint TouchTools::lastTouch = {0, 0, 0, false};
bool TouchTools::touchEnabled = true;
unsigned long TouchTools::lastTouchTime = 0;
std::function<void(int16_t, int16_t)> TouchTools::touchCallback = nullptr;
std::function<void(int16_t, int16_t)> TouchTools::releaseCallback = nullptr;
std::function<void(int16_t, int16_t, int16_t, int16_t)> TouchTools::swipeCallback = nullptr;
TouchPoint TouchTools::gestureStart = {0, 0, 0, false};
unsigned long TouchTools::gestureStartTime = 0;
bool TouchTools::gestureActive = false;

// Touch history for gesture detection
static std::vector<TouchPoint> touchHistory;
static const size_t MAX_TOUCH_HISTORY = 50;

void TouchTools::init() {
    touchscreen.begin();
    touchscreen.setRotation(0);
    
    // Try to load calibration from file
    if (!loadCalibrationFromFile()) {
        // Default calibration values for CYD
        setCalibration(0.066, 0.089, -20, -20);
    }
}

void TouchTools::registerTools() {
    // Get touch state tool
    JsonDocument touchStateParams;
    mcpServer.registerTool("touch.getState", "Get current touch state and position", touchStateParams, getTouchState);
    
    // Enable/disable touch tool
    JsonDocument enableParams;
    enableParams["enabled"]["type"] = "boolean";
    enableParams["enabled"]["required"] = true;
    mcpServer.registerTool("touch.enable", "Enable or disable touch input", enableParams, enableTouch);
    
    // Calibrate touch tool
    JsonDocument calibrateParams;
    calibrateParams["points"]["type"] = "array";
    calibrateParams["points"]["required"] = true;
    calibrateParams["points"]["description"] = "Array of calibration points [{x, y, touchX, touchY}]";
    mcpServer.registerTool("touch.calibrate", "Calibrate touch screen with reference points", calibrateParams, calibrateTouch);
    
    // Get touch history tool
    JsonDocument historyParams;
    historyParams["count"]["type"] = "integer";
    historyParams["count"]["default"] = 10;
    historyParams["count"]["maximum"] = 50;
    mcpServer.registerTool("touch.getHistory", "Get recent touch history", historyParams, getTouchHistory);
    
    // Clear touch history tool
    JsonDocument clearHistoryParams;
    mcpServer.registerTool("touch.clearHistory", "Clear touch history", clearHistoryParams, clearTouchHistory);
    
    // Simulate touch tool
    JsonDocument simulateParams;
    simulateParams["x"]["type"] = "integer";
    simulateParams["x"]["required"] = true;
    simulateParams["y"]["type"] = "integer";
    simulateParams["y"]["required"] = true;
    simulateParams["duration"]["type"] = "integer";
    simulateParams["duration"]["default"] = 100;
    simulateParams["duration"]["description"] = "Touch duration in milliseconds";
    mcpServer.registerTool("touch.simulate", "Simulate a touch event", simulateParams, simulateTouch);
    
    // Get calibration tool
    JsonDocument getCalibParams;
    mcpServer.registerTool("touch.getCalibration", "Get current touch calibration values", getCalibParams, getTouchCalibration);
    
    // Save calibration tool
    JsonDocument saveCalibParams;
    mcpServer.registerTool("touch.saveCalibration", "Save current calibration to file", saveCalibParams, saveTouchCalibration);
    
    // Load calibration tool
    JsonDocument loadCalibParams;
    mcpServer.registerTool("touch.loadCalibration", "Load calibration from file", loadCalibParams, loadTouchCalibration);
}

void TouchTools::loop() {
    if (!touchEnabled) return;
    
    TouchPoint current = getCalibratedTouch();
    
    // Detect touch state changes
    if (current.touched && !lastTouch.touched) {
        // Touch started
        lastTouchTime = millis();
        gestureStart = current;
        gestureStartTime = lastTouchTime;
        gestureActive = true;
        
        if (touchCallback) {
            touchCallback(current.x, current.y);
        }
        
        // Send notification
        JsonDocument notification;
        notification["event"] = "touchStart";
        notification["x"] = current.x;
        notification["y"] = current.y;
        notification["pressure"] = current.pressure;
        mcpServer.broadcastNotification("touch.event", notification);
    }
    else if (!current.touched && lastTouch.touched) {
        // Touch ended
        if (releaseCallback) {
            releaseCallback(lastTouch.x, lastTouch.y);
        }
        
        // Check for swipe gesture
        if (gestureActive) {
            detectGestures(lastTouch);
        }
        
        gestureActive = false;
        
        // Send notification
        JsonDocument notification;
        notification["event"] = "touchEnd";
        notification["x"] = lastTouch.x;
        notification["y"] = lastTouch.y;
        notification["duration"] = millis() - lastTouchTime;
        mcpServer.broadcastNotification("touch.event", notification);
    }
    else if (current.touched && lastTouch.touched) {
        // Touch moved
        if (abs(current.x - lastTouch.x) > 2 || abs(current.y - lastTouch.y) > 2) {
            JsonDocument notification;
            notification["event"] = "touchMove";
            notification["x"] = current.x;
            notification["y"] = current.y;
            notification["deltaX"] = current.x - lastTouch.x;
            notification["deltaY"] = current.y - lastTouch.y;
            mcpServer.broadcastNotification("touch.event", notification);
        }
    }
    
    // Update touch history
    if (current.touched) {
        touchHistory.push_back(current);
        if (touchHistory.size() > MAX_TOUCH_HISTORY) {
            touchHistory.erase(touchHistory.begin());
        }
    }
    
    lastTouch = current;
}

JsonDocument TouchTools::getTouchState(const JsonDocument& params) {
    TouchPoint current = getCalibratedTouch();
    
    JsonDocument result;
    result["touched"] = current.touched;
    result["x"] = current.x;
    result["y"] = current.y;
    result["pressure"] = current.pressure;
    result["enabled"] = touchEnabled;
    result["calibrated"] = calibration.isCalibrated;
    
    return result;
}

JsonDocument TouchTools::enableTouch(const JsonDocument& params) {
    touchEnabled = params["enabled"];
    
    JsonDocument result;
    result["success"] = true;
    result["enabled"] = touchEnabled;
    
    return result;
}

JsonDocument TouchTools::calibrateTouch(const JsonDocument& params) {
    JsonArray points = params["points"].as<JsonArray>();
    
    if (points.size() < 3) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Need at least 3 calibration points";
        return result;
    }
    
    // Simple calibration using linear transformation
    float sumX = 0, sumY = 0, sumTX = 0, sumTY = 0;
    float sumX2 = 0, sumY2 = 0, sumXTX = 0, sumYTY = 0;
    int n = points.size();
    
    for (JsonObject point : points) {
        float x = point["x"];
        float y = point["y"];
        float tx = point["touchX"];
        float ty = point["touchY"];
        
        sumX += x;
        sumY += y;
        sumTX += tx;
        sumTY += ty;
        sumX2 += x * x;
        sumY2 += y * y;
        sumXTX += x * tx;
        sumYTY += y * ty;
    }
    
    // Calculate scale and offset
    calibration.xScale = (n * sumXTX - sumX * sumTX) / (n * sumX2 - sumX * sumX);
    calibration.yScale = (n * sumYTY - sumY * sumTY) / (n * sumY2 - sumY * sumY);
    calibration.xOffset = (sumTX - calibration.xScale * sumX) / n;
    calibration.yOffset = (sumTY - calibration.yScale * sumY) / n;
    calibration.isCalibrated = true;
    
    // Save calibration
    saveCalibrationToFile();
    
    JsonDocument result;
    result["success"] = true;
    result["xScale"] = calibration.xScale;
    result["yScale"] = calibration.yScale;
    result["xOffset"] = calibration.xOffset;
    result["yOffset"] = calibration.yOffset;
    
    return result;
}

JsonDocument TouchTools::getTouchHistory(const JsonDocument& params) {
    int count = params["count"] | 10;
    count = min(count, (int)touchHistory.size());
    
    JsonDocument result;
    JsonArray history = result.createNestedArray("history");
    
    int startIdx = max(0, (int)touchHistory.size() - count);
    for (int i = startIdx; i < touchHistory.size(); i++) {
        JsonObject point = history.createNestedObject();
        point["x"] = touchHistory[i].x;
        point["y"] = touchHistory[i].y;
        point["pressure"] = touchHistory[i].pressure;
        point["index"] = i;
    }
    
    result["count"] = count;
    result["total"] = touchHistory.size();
    
    return result;
}

JsonDocument TouchTools::clearTouchHistory(const JsonDocument& params) {
    touchHistory.clear();
    
    JsonDocument result;
    result["success"] = true;
    result["cleared"] = true;
    
    return result;
}

JsonDocument TouchTools::simulateTouch(const JsonDocument& params) {
    int x = params["x"];
    int y = params["y"];
    int duration = params["duration"] | 100;
    
    // Simulate touch start
    if (touchCallback) {
        touchCallback(x, y);
    }
    
    JsonDocument startNotification;
    startNotification["event"] = "touchStart";
    startNotification["x"] = x;
    startNotification["y"] = y;
    startNotification["simulated"] = true;
    mcpServer.broadcastNotification("touch.event", startNotification);
    
    // Schedule touch end
    delay(duration);
    
    if (releaseCallback) {
        releaseCallback(x, y);
    }
    
    JsonDocument endNotification;
    endNotification["event"] = "touchEnd";
    endNotification["x"] = x;
    endNotification["y"] = y;
    endNotification["duration"] = duration;
    endNotification["simulated"] = true;
    mcpServer.broadcastNotification("touch.event", endNotification);
    
    JsonDocument result;
    result["success"] = true;
    result["x"] = x;
    result["y"] = y;
    result["duration"] = duration;
    
    return result;
}

JsonDocument TouchTools::getTouchCalibration(const JsonDocument& params) {
    JsonDocument result;
    result["xScale"] = calibration.xScale;
    result["yScale"] = calibration.yScale;
    result["xOffset"] = calibration.xOffset;
    result["yOffset"] = calibration.yOffset;
    result["isCalibrated"] = calibration.isCalibrated;
    
    return result;
}

JsonDocument TouchTools::saveTouchCalibration(const JsonDocument& params) {
    bool success = saveCalibrationToFile();
    
    JsonDocument result;
    result["success"] = success;
    if (!success) {
        result["error"] = "Failed to save calibration file";
    }
    
    return result;
}

JsonDocument TouchTools::loadTouchCalibration(const JsonDocument& params) {
    bool success = loadCalibrationFromFile();
    
    JsonDocument result;
    result["success"] = success;
    if (success) {
        result["xScale"] = calibration.xScale;
        result["yScale"] = calibration.yScale;
        result["xOffset"] = calibration.xOffset;
        result["yOffset"] = calibration.yOffset;
    } else {
        result["error"] = "Failed to load calibration file";
    }
    
    return result;
}

TouchPoint TouchTools::getRawTouch() {
    TouchPoint point;
    
    if (touchscreen.tirqTouched() && touchscreen.touched()) {
        TS_Point p = touchscreen.getPoint();
        point.x = p.x;
        point.y = p.y;
        point.pressure = p.z;
        point.touched = true;
    } else {
        point.touched = false;
    }
    
    return point;
}

TouchPoint TouchTools::getCalibratedTouch() {
    TouchPoint raw = getRawTouch();
    TouchPoint calibrated = raw;
    
    if (raw.touched && calibration.isCalibrated) {
        calibrated.x = (raw.x * calibration.xScale) + calibration.xOffset;
        calibrated.y = (raw.y * calibration.yScale) + calibration.yOffset;
        
        // Constrain to screen bounds
        calibrated.x = constrain(calibrated.x, 0, SCREEN_WIDTH - 1);
        calibrated.y = constrain(calibrated.y, 0, SCREEN_HEIGHT - 1);
    }
    
    return calibrated;
}

void TouchTools::setCalibration(float xScale, float yScale, int16_t xOffset, int16_t yOffset) {
    calibration.xScale = xScale;
    calibration.yScale = yScale;
    calibration.xOffset = xOffset;
    calibration.yOffset = yOffset;
    calibration.isCalibrated = true;
}

bool TouchTools::loadCalibrationFromFile() {
    if (!SPIFFS.exists(TOUCH_CALIBRATION_FILE)) {
        return false;
    }
    
    File file = SPIFFS.open(TOUCH_CALIBRATION_FILE, "r");
    if (!file) {
        return false;
    }
    
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, file);
    file.close();
    
    if (error) {
        return false;
    }
    
    calibration.xScale = doc["xScale"] | 1.0;
    calibration.yScale = doc["yScale"] | 1.0;
    calibration.xOffset = doc["xOffset"] | 0;
    calibration.yOffset = doc["yOffset"] | 0;
    calibration.isCalibrated = true;
    
    return true;
}

bool TouchTools::saveCalibrationToFile() {
    File file = SPIFFS.open(TOUCH_CALIBRATION_FILE, "w");
    if (!file) {
        return false;
    }
    
    JsonDocument doc;
    doc["xScale"] = calibration.xScale;
    doc["yScale"] = calibration.yScale;
    doc["xOffset"] = calibration.xOffset;
    doc["yOffset"] = calibration.yOffset;
    
    serializeJson(doc, file);
    file.close();
    
    return true;
}

void TouchTools::detectGestures(const TouchPoint& current) {
    if (!gestureActive) return;
    
    int16_t dx = current.x - gestureStart.x;
    int16_t dy = current.y - gestureStart.y;
    unsigned long duration = millis() - gestureStartTime;
    
    // Minimum swipe distance and maximum duration
    const int MIN_SWIPE_DISTANCE = 50;
    const unsigned long MAX_SWIPE_DURATION = 500;
    
    if (abs(dx) > MIN_SWIPE_DISTANCE || abs(dy) > MIN_SWIPE_DISTANCE) {
        if (duration < MAX_SWIPE_DURATION) {
            // Swipe detected
            String direction = getSwipeDirection(dx, dy);
            
            if (swipeCallback) {
                swipeCallback(gestureStart.x, gestureStart.y, current.x, current.y);
            }
            
            JsonDocument notification;
            notification["event"] = "swipe";
            notification["direction"] = direction;
            notification["startX"] = gestureStart.x;
            notification["startY"] = gestureStart.y;
            notification["endX"] = current.x;
            notification["endY"] = current.y;
            notification["distance"] = sqrt(dx*dx + dy*dy);
            notification["duration"] = duration;
            mcpServer.broadcastNotification("touch.gesture", notification);
        }
    }
}

String TouchTools::getSwipeDirection(int16_t dx, int16_t dy) {
    if (abs(dx) > abs(dy)) {
        return dx > 0 ? "right" : "left";
    } else {
        return dy > 0 ? "down" : "up";
    }
}

void TouchTools::onTouch(std::function<void(int16_t, int16_t)> callback) {
    touchCallback = callback;
}

void TouchTools::onRelease(std::function<void(int16_t, int16_t)> callback) {
    releaseCallback = callback;
}

void TouchTools::onSwipe(std::function<void(int16_t, int16_t, int16_t, int16_t)> callback) {
    swipeCallback = callback;
}