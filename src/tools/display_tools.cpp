#include "tools/display_tools.h"
#include "config.h"

TFT_eSPI DisplayTools::tft = TFT_eSPI();
uint8_t DisplayTools::currentBrightness = DEFAULT_BRIGHTNESS;
uint16_t DisplayTools::currentRotation = 0;
bool DisplayTools::backlightState = true;

void DisplayTools::init() {
    tft.init();
    tft.setRotation(0);
    tft.fillScreen(TFT_BLACK);
    
    pinMode(BACKLIGHT_PIN, OUTPUT);
    updateBacklight();
}

void DisplayTools::registerTools() {
    // Clear screen tool
    JsonDocument clearParams;
    clearParams["color"]["type"] = "string";
    clearParams["color"]["description"] = "Background color (hex or name)";
    clearParams["color"]["default"] = "black";
    mcpServer.registerTool("display.clear", "Clear the display screen", clearParams, clearScreen);
    
    // Draw text tool
    JsonDocument textParams;
    textParams["text"]["type"] = "string";
    textParams["text"]["required"] = true;
    textParams["x"]["type"] = "integer";
    textParams["x"]["required"] = true;
    textParams["y"]["type"] = "integer";
    textParams["y"]["required"] = true;
    textParams["color"]["type"] = "string";
    textParams["color"]["default"] = "white";
    textParams["size"]["type"] = "integer";
    textParams["size"]["default"] = 1;
    textParams["center"]["type"] = "boolean";
    textParams["center"]["default"] = false;
    mcpServer.registerTool("display.text", "Draw text on the display", textParams, drawText);
    
    // Draw line tool
    JsonDocument lineParams;
    lineParams["x1"]["type"] = "integer";
    lineParams["x1"]["required"] = true;
    lineParams["y1"]["type"] = "integer";
    lineParams["y1"]["required"] = true;
    lineParams["x2"]["type"] = "integer";
    lineParams["x2"]["required"] = true;
    lineParams["y2"]["type"] = "integer";
    lineParams["y2"]["required"] = true;
    lineParams["color"]["type"] = "string";
    lineParams["color"]["default"] = "white";
    lineParams["thickness"]["type"] = "integer";
    lineParams["thickness"]["default"] = 1;
    mcpServer.registerTool("display.line", "Draw a line on the display", lineParams, drawLine);
    
    // Draw rectangle tool
    JsonDocument rectParams;
    rectParams["x"]["type"] = "integer";
    rectParams["x"]["required"] = true;
    rectParams["y"]["type"] = "integer";
    rectParams["y"]["required"] = true;
    rectParams["width"]["type"] = "integer";
    rectParams["width"]["required"] = true;
    rectParams["height"]["type"] = "integer";
    rectParams["height"]["required"] = true;
    rectParams["color"]["type"] = "string";
    rectParams["color"]["default"] = "white";
    rectParams["thickness"]["type"] = "integer";
    rectParams["thickness"]["default"] = 1;
    mcpServer.registerTool("display.rectangle", "Draw a rectangle outline", rectParams, drawRectangle);
    
    // Fill rectangle tool
    JsonDocument fillRectParams;
    fillRectParams["x"]["type"] = "integer";
    fillRectParams["x"]["required"] = true;
    fillRectParams["y"]["type"] = "integer";
    fillRectParams["y"]["required"] = true;
    fillRectParams["width"]["type"] = "integer";
    fillRectParams["width"]["required"] = true;
    fillRectParams["height"]["type"] = "integer";
    fillRectParams["height"]["required"] = true;
    fillRectParams["color"]["type"] = "string";
    fillRectParams["color"]["default"] = "white";
    mcpServer.registerTool("display.fillRectangle", "Draw a filled rectangle", fillRectParams, fillRectangle);
    
    // Draw circle tool
    JsonDocument circleParams;
    circleParams["x"]["type"] = "integer";
    circleParams["x"]["required"] = true;
    circleParams["y"]["type"] = "integer";
    circleParams["y"]["required"] = true;
    circleParams["radius"]["type"] = "integer";
    circleParams["radius"]["required"] = true;
    circleParams["color"]["type"] = "string";
    circleParams["color"]["default"] = "white";
    circleParams["thickness"]["type"] = "integer";
    circleParams["thickness"]["default"] = 1;
    mcpServer.registerTool("display.circle", "Draw a circle outline", circleParams, drawCircle);
    
    // Fill circle tool
    JsonDocument fillCircleParams;
    fillCircleParams["x"]["type"] = "integer";
    fillCircleParams["x"]["required"] = true;
    fillCircleParams["y"]["type"] = "integer";
    fillCircleParams["y"]["required"] = true;
    fillCircleParams["radius"]["type"] = "integer";
    fillCircleParams["radius"]["required"] = true;
    fillCircleParams["color"]["type"] = "string";
    fillCircleParams["color"]["default"] = "white";
    mcpServer.registerTool("display.fillCircle", "Draw a filled circle", fillCircleParams, fillCircle);
    
    // Set backlight tool
    JsonDocument backlightParams;
    backlightParams["state"]["type"] = "boolean";
    backlightParams["state"]["required"] = true;
    mcpServer.registerTool("display.backlight", "Turn backlight on/off", backlightParams, setBacklight);
    
    // Set brightness tool
    JsonDocument brightnessParams;
    brightnessParams["level"]["type"] = "integer";
    brightnessParams["level"]["required"] = true;
    brightnessParams["level"]["minimum"] = 0;
    brightnessParams["level"]["maximum"] = 255;
    mcpServer.registerTool("display.brightness", "Set display brightness (0-255)", brightnessParams, setBrightness);
    
    // Set rotation tool
    JsonDocument rotationParams;
    rotationParams["rotation"]["type"] = "integer";
    rotationParams["rotation"]["required"] = true;
    rotationParams["rotation"]["enum"] = JsonArray();
    rotationParams["rotation"]["enum"].add(0);
    rotationParams["rotation"]["enum"].add(1);
    rotationParams["rotation"]["enum"].add(2);
    rotationParams["rotation"]["enum"].add(3);
    mcpServer.registerTool("display.rotation", "Set display rotation (0-3)", rotationParams, setRotation);
    
    // Get screen info tool
    JsonDocument infoParams;
    mcpServer.registerTool("display.info", "Get display information", infoParams, getScreenInfo);
    
    // Draw pixel tool
    JsonDocument pixelParams;
    pixelParams["x"]["type"] = "integer";
    pixelParams["x"]["required"] = true;
    pixelParams["y"]["type"] = "integer";
    pixelParams["y"]["required"] = true;
    pixelParams["color"]["type"] = "string";
    pixelParams["color"]["default"] = "white";
    mcpServer.registerTool("display.pixel", "Draw a single pixel", pixelParams, drawPixel);
    
    // Draw progress bar tool
    JsonDocument progressParams;
    progressParams["x"]["type"] = "integer";
    progressParams["x"]["required"] = true;
    progressParams["y"]["type"] = "integer";
    progressParams["y"]["required"] = true;
    progressParams["width"]["type"] = "integer";
    progressParams["width"]["required"] = true;
    progressParams["height"]["type"] = "integer";
    progressParams["height"]["required"] = true;
    progressParams["value"]["type"] = "number";
    progressParams["value"]["required"] = true;
    progressParams["value"]["minimum"] = 0;
    progressParams["value"]["maximum"] = 100;
    progressParams["barColor"]["type"] = "string";
    progressParams["barColor"]["default"] = "green";
    progressParams["bgColor"]["type"] = "string";
    progressParams["bgColor"]["default"] = "darkgray";
    progressParams["borderColor"]["type"] = "string";
    progressParams["borderColor"]["default"] = "white";
    mcpServer.registerTool("display.progressBar", "Draw a progress bar", progressParams, drawProgressBar);
}

JsonDocument DisplayTools::clearScreen(const JsonDocument& params) {
    String colorStr = params["color"] | "black";
    uint16_t color = colorFromHex(colorStr);
    
    tft.fillScreen(color);
    
    JsonDocument result;
    result["success"] = true;
    result["color"] = colorStr;
    return result;
}

JsonDocument DisplayTools::drawText(const JsonDocument& params) {
    String text = params["text"];
    int x = params["x"];
    int y = params["y"];
    String colorStr = params["color"] | "white";
    int size = params["size"] | 1;
    bool center = params["center"] | false;
    
    uint16_t color = colorFromHex(colorStr);
    
    tft.setTextColor(color);
    tft.setTextSize(size);
    
    if (center) {
        int16_t x1, y1;
        uint16_t w, h;
        tft.getTextBounds(text, x, y, &x1, &y1, &w, &h);
        x = x - w/2;
        y = y - h/2;
    }
    
    tft.setCursor(x, y);
    tft.print(text);
    
    JsonDocument result;
    result["success"] = true;
    result["text"] = text;
    result["x"] = x;
    result["y"] = y;
    return result;
}

JsonDocument DisplayTools::drawLine(const JsonDocument& params) {
    int x1 = params["x1"];
    int y1 = params["y1"];
    int x2 = params["x2"];
    int y2 = params["y2"];
    String colorStr = params["color"] | "white";
    int thickness = params["thickness"] | 1;
    
    uint16_t color = colorFromHex(colorStr);
    
    if (thickness == 1) {
        tft.drawLine(x1, y1, x2, y2, color);
    } else {
        // Draw multiple lines for thickness
        for (int i = 0; i < thickness; i++) {
            tft.drawLine(x1, y1 + i, x2, y2 + i, color);
            tft.drawLine(x1 + i, y1, x2 + i, y2, color);
        }
    }
    
    JsonDocument result;
    result["success"] = true;
    result["from"]["x"] = x1;
    result["from"]["y"] = y1;
    result["to"]["x"] = x2;
    result["to"]["y"] = y2;
    return result;
}

JsonDocument DisplayTools::drawRectangle(const JsonDocument& params) {
    int x = params["x"];
    int y = params["y"];
    int width = params["width"];
    int height = params["height"];
    String colorStr = params["color"] | "white";
    int thickness = params["thickness"] | 1;
    
    uint16_t color = colorFromHex(colorStr);
    
    if (thickness == 1) {
        tft.drawRect(x, y, width, height, color);
    } else {
        for (int i = 0; i < thickness; i++) {
            tft.drawRect(x + i, y + i, width - 2*i, height - 2*i, color);
        }
    }
    
    JsonDocument result;
    result["success"] = true;
    result["x"] = x;
    result["y"] = y;
    result["width"] = width;
    result["height"] = height;
    return result;
}

JsonDocument DisplayTools::fillRectangle(const JsonDocument& params) {
    int x = params["x"];
    int y = params["y"];
    int width = params["width"];
    int height = params["height"];
    String colorStr = params["color"] | "white";
    
    uint16_t color = colorFromHex(colorStr);
    tft.fillRect(x, y, width, height, color);
    
    JsonDocument result;
    result["success"] = true;
    result["x"] = x;
    result["y"] = y;
    result["width"] = width;
    result["height"] = height;
    return result;
}

JsonDocument DisplayTools::drawCircle(const JsonDocument& params) {
    int x = params["x"];
    int y = params["y"];
    int radius = params["radius"];
    String colorStr = params["color"] | "white";
    int thickness = params["thickness"] | 1;
    
    uint16_t color = colorFromHex(colorStr);
    
    if (thickness == 1) {
        tft.drawCircle(x, y, radius, color);
    } else {
        for (int i = 0; i < thickness; i++) {
            tft.drawCircle(x, y, radius - i, color);
        }
    }
    
    JsonDocument result;
    result["success"] = true;
    result["x"] = x;
    result["y"] = y;
    result["radius"] = radius;
    return result;
}

JsonDocument DisplayTools::fillCircle(const JsonDocument& params) {
    int x = params["x"];
    int y = params["y"];
    int radius = params["radius"];
    String colorStr = params["color"] | "white";
    
    uint16_t color = colorFromHex(colorStr);
    tft.fillCircle(x, y, radius, color);
    
    JsonDocument result;
    result["success"] = true;
    result["x"] = x;
    result["y"] = y;
    result["radius"] = radius;
    return result;
}

JsonDocument DisplayTools::setBacklight(const JsonDocument& params) {
    backlightState = params["state"];
    updateBacklight();
    
    JsonDocument result;
    result["success"] = true;
    result["state"] = backlightState;
    return result;
}

JsonDocument DisplayTools::setBrightness(const JsonDocument& params) {
    currentBrightness = params["level"];
    updateBacklight();
    
    JsonDocument result;
    result["success"] = true;
    result["brightness"] = currentBrightness;
    return result;
}

JsonDocument DisplayTools::setRotation(const JsonDocument& params) {
    currentRotation = params["rotation"];
    tft.setRotation(currentRotation);
    
    JsonDocument result;
    result["success"] = true;
    result["rotation"] = currentRotation;
    result["width"] = tft.width();
    result["height"] = tft.height();
    return result;
}

JsonDocument DisplayTools::drawPixel(const JsonDocument& params) {
    int x = params["x"];
    int y = params["y"];
    String colorStr = params["color"] | "white";
    
    uint16_t color = colorFromHex(colorStr);
    tft.drawPixel(x, y, color);
    
    JsonDocument result;
    result["success"] = true;
    result["x"] = x;
    result["y"] = y;
    return result;
}

JsonDocument DisplayTools::getScreenInfo(const JsonDocument& params) {
    JsonDocument result;
    result["width"] = tft.width();
    result["height"] = tft.height();
    result["rotation"] = currentRotation;
    result["brightness"] = currentBrightness;
    result["backlight"] = backlightState;
    result["colorDepth"] = 16;
    result["driver"] = "ILI9341";
    return result;
}

JsonDocument DisplayTools::drawProgressBar(const JsonDocument& params) {
    int x = params["x"];
    int y = params["y"];
    int width = params["width"];
    int height = params["height"];
    float value = params["value"];
    String barColorStr = params["barColor"] | "green";
    String bgColorStr = params["bgColor"] | "darkgray";
    String borderColorStr = params["borderColor"] | "white";
    
    uint16_t barColor = colorFromHex(barColorStr);
    uint16_t bgColor = colorFromHex(bgColorStr);
    uint16_t borderColor = colorFromHex(borderColorStr);
    
    // Draw border
    tft.drawRect(x, y, width, height, borderColor);
    
    // Draw background
    tft.fillRect(x + 1, y + 1, width - 2, height - 2, bgColor);
    
    // Draw progress bar
    int barWidth = (int)((width - 2) * (value / 100.0));
    if (barWidth > 0) {
        tft.fillRect(x + 1, y + 1, barWidth, height - 2, barColor);
    }
    
    JsonDocument result;
    result["success"] = true;
    result["value"] = value;
    return result;
}

uint16_t DisplayTools::colorFromRGB(uint8_t r, uint8_t g, uint8_t b) {
    return tft.color565(r, g, b);
}

uint16_t DisplayTools::colorFromHex(const String& hex) {
    String color = hex;
    color.toLowerCase();
    
    // Common color names
    if (color == "black") return TFT_BLACK;
    if (color == "white") return TFT_WHITE;
    if (color == "red") return TFT_RED;
    if (color == "green") return TFT_GREEN;
    if (color == "blue") return TFT_BLUE;
    if (color == "yellow") return TFT_YELLOW;
    if (color == "cyan") return TFT_CYAN;
    if (color == "magenta") return TFT_MAGENTA;
    if (color == "gray" || color == "grey") return TFT_DARKGREY;
    if (color == "darkgray" || color == "darkgrey") return TFT_DARKGREY;
    if (color == "lightgray" || color == "lightgrey") return TFT_LIGHTGREY;
    if (color == "orange") return TFT_ORANGE;
    if (color == "purple") return TFT_PURPLE;
    if (color == "brown") return TFT_BROWN;
    if (color == "pink") return TFT_PINK;
    
    // Hex color
    if (color.startsWith("#")) {
        color = color.substring(1);
    }
    
    if (color.length() == 6) {
        long rgb = strtol(color.c_str(), NULL, 16);
        uint8_t r = (rgb >> 16) & 0xFF;
        uint8_t g = (rgb >> 8) & 0xFF;
        uint8_t b = rgb & 0xFF;
        return colorFromRGB(r, g, b);
    }
    
    return TFT_WHITE; // Default
}

void DisplayTools::updateBacklight() {
    if (backlightState) {
        analogWrite(BACKLIGHT_PIN, currentBrightness);
    } else {
        analogWrite(BACKLIGHT_PIN, 0);
    }
}