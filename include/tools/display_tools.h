#ifndef DISPLAY_TOOLS_H
#define DISPLAY_TOOLS_H

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "mcp_server.h"

class DisplayTools {
private:
    static TFT_eSPI tft;
    static uint8_t currentBrightness;
    static uint16_t currentRotation;
    static bool backlightState;
    
public:
    static void init();
    static void registerTools();
    
    // Tool handlers
    static JsonDocument clearScreen(const JsonDocument& params);
    static JsonDocument drawText(const JsonDocument& params);
    static JsonDocument drawLine(const JsonDocument& params);
    static JsonDocument drawRectangle(const JsonDocument& params);
    static JsonDocument drawCircle(const JsonDocument& params);
    static JsonDocument drawTriangle(const JsonDocument& params);
    static JsonDocument fillRectangle(const JsonDocument& params);
    static JsonDocument fillCircle(const JsonDocument& params);
    static JsonDocument fillTriangle(const JsonDocument& params);
    static JsonDocument setBacklight(const JsonDocument& params);
    static JsonDocument setBrightness(const JsonDocument& params);
    static JsonDocument setRotation(const JsonDocument& params);
    static JsonDocument drawPixel(const JsonDocument& params);
    static JsonDocument drawBitmap(const JsonDocument& params);
    static JsonDocument getScreenInfo(const JsonDocument& params);
    static JsonDocument takeScreenshot(const JsonDocument& params);
    static JsonDocument drawProgressBar(const JsonDocument& params);
    static JsonDocument drawGauge(const JsonDocument& params);
    static JsonDocument setTextColor(const JsonDocument& params);
    static JsonDocument setTextSize(const JsonDocument& params);
    static JsonDocument scrollText(const JsonDocument& params);
    static JsonDocument drawQRCode(const JsonDocument& params);
    
    // Helper functions
    static uint16_t colorFromRGB(uint8_t r, uint8_t g, uint8_t b);
    static uint16_t colorFromHex(const String& hex);
    static void updateBacklight();
};

#endif // DISPLAY_TOOLS_H