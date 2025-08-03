#ifndef TOUCH_TOOLS_H
#define TOUCH_TOOLS_H

#include <Arduino.h>
#include <XPT2046_Touchscreen.h>
#include "mcp_server.h"

struct TouchPoint {
    int16_t x;
    int16_t y;
    uint16_t pressure;
    bool touched;
};

struct TouchCalibration {
    float xScale;
    float yScale;
    int16_t xOffset;
    int16_t yOffset;
    bool isCalibrated;
};

class TouchTools {
private:
    static XPT2046_Touchscreen touchscreen;
    static TouchCalibration calibration;
    static TouchPoint lastTouch;
    static bool touchEnabled;
    static unsigned long lastTouchTime;
    static std::function<void(int16_t, int16_t)> touchCallback;
    static std::function<void(int16_t, int16_t)> releaseCallback;
    static std::function<void(int16_t, int16_t, int16_t, int16_t)> swipeCallback;
    
    // Gesture detection
    static TouchPoint gestureStart;
    static unsigned long gestureStartTime;
    static bool gestureActive;
    
public:
    static void init();
    static void registerTools();
    static void loop();
    
    // Tool handlers
    static JsonDocument getTouchState(const JsonDocument& params);
    static JsonDocument enableTouch(const JsonDocument& params);
    static JsonDocument calibrateTouch(const JsonDocument& params);
    static JsonDocument setTouchArea(const JsonDocument& params);
    static JsonDocument getTouchHistory(const JsonDocument& params);
    static JsonDocument clearTouchHistory(const JsonDocument& params);
    static JsonDocument simulateTouch(const JsonDocument& params);
    static JsonDocument setGestureDetection(const JsonDocument& params);
    static JsonDocument getTouchCalibration(const JsonDocument& params);
    static JsonDocument saveTouchCalibration(const JsonDocument& params);
    static JsonDocument loadTouchCalibration(const JsonDocument& params);
    
    // Helper functions
    static TouchPoint getRawTouch();
    static TouchPoint getCalibratedTouch();
    static void setCalibration(float xScale, float yScale, int16_t xOffset, int16_t yOffset);
    static bool loadCalibrationFromFile();
    static bool saveCalibrationToFile();
    
    // Event callbacks
    static void onTouch(std::function<void(int16_t, int16_t)> callback);
    static void onRelease(std::function<void(int16_t, int16_t)> callback);
    static void onSwipe(std::function<void(int16_t, int16_t, int16_t, int16_t)> callback);
    
private:
    static void detectGestures(const TouchPoint& current);
    static String getSwipeDirection(int16_t dx, int16_t dy);
};

#endif // TOUCH_TOOLS_H