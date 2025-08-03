#include <Arduino.h>
#include "config.h"
#include "mcp_server.h"
#include "tools/display_tools.h"
#include "tools/touch_tools.h"
#include "tools/gpio_tools.h"
#include "tools/sensor_tools.h"
#include "tools/network_tools.h"
#include "tools/system_tools.h"
#include "tools/file_tools.h"
#include "tools/audio_tools.h"

// Task handles
TaskHandle_t mcpTaskHandle = NULL;
TaskHandle_t displayTaskHandle = NULL;
TaskHandle_t sensorTaskHandle = NULL;

// Status variables
bool systemReady = false;
unsigned long lastStatusUpdate = 0;

// Function prototypes
void mcpTask(void *pvParameters);
void displayTask(void *pvParameters);
void sensorTask(void *pvParameters);
void showBootScreen();
void showMainScreen();
void updateStatusBar();
void handleTouchInput();

void setup() {
    // Initialize serial communication
    Serial.begin(SERIAL_BAUD_RATE);
    Serial.println("\n\nESP32 CYD MCP Server Starting...");
    
    // Initialize display first for boot screen
    DisplayTools::init();
    showBootScreen();
    
    // Initialize file system
    FileTools::init();
    
    // Initialize hardware components
    TouchTools::init();
    GPIOTools::init();
    SensorTools::init();
    AudioTools::init();
    
    // Play startup sound
    AudioTools::playNotification(JsonDocument());
    
    // Initialize network
    NetworkTools::init();
    
    // Initialize system tools
    SystemTools::init();
    
    // Initialize MCP server
    mcpServer.begin();
    
    // Register all tool sets
    DisplayTools::registerTools();
    TouchTools::registerTools();
    GPIOTools::registerTools();
    SensorTools::registerTools();
    NetworkTools::registerTools();
    SystemTools::registerTools();
    FileTools::registerTools();
    AudioTools::registerTools();
    
    // Create tasks
    xTaskCreatePinnedToCore(
        mcpTask,
        "MCP Task",
        8192,
        NULL,
        2,
        &mcpTaskHandle,
        1
    );
    
    xTaskCreatePinnedToCore(
        displayTask,
        "Display Task",
        4096,
        NULL,
        1,
        &displayTaskHandle,
        0
    );
    
    xTaskCreatePinnedToCore(
        sensorTask,
        "Sensor Task",
        4096,
        NULL,
        1,
        &sensorTaskHandle,
        0
    );
    
    // Set up touch callbacks
    TouchTools::onTouch([](int16_t x, int16_t y) {
        Serial.printf("Touch at: %d, %d\n", x, y);
    });
    
    TouchTools::onSwipe([](int16_t x1, int16_t y1, int16_t x2, int16_t y2) {
        Serial.printf("Swipe from (%d,%d) to (%d,%d)\n", x1, y1, x2, y2);
    });
    
    systemReady = true;
    Serial.println("System ready!");
    
    // Show main screen
    showMainScreen();
}

void loop() {
    // Main loop runs on core 1 with WiFi
    
    // Handle touch input
    TouchTools::loop();
    handleTouchInput();
    
    // Handle GPIO interrupts
    GPIOTools::loop();
    
    // Handle audio/melody playback
    AudioTools::loop();
    
    // Update status bar periodically
    if (millis() - lastStatusUpdate > 1000) {
        updateStatusBar();
        lastStatusUpdate = millis();
    }
    
    delay(10); // Small delay to prevent watchdog issues
}

void mcpTask(void *pvParameters) {
    Serial.println("MCP Task started on core 1");
    
    while (true) {
        // Handle MCP server
        mcpServer.loop();
        
        // Handle network operations
        NetworkTools::loop();
        
        // Handle file operations
        FileTools::loop();
        
        vTaskDelay(1);
    }
}

void displayTask(void *pvParameters) {
    Serial.println("Display Task started on core 0");
    
    while (true) {
        // Update display based on system state
        if (systemReady) {
            // Could update display elements here
        }
        
        vTaskDelay(50 / portTICK_PERIOD_MS);
    }
}

void sensorTask(void *pvParameters) {
    Serial.println("Sensor Task started on core 0");
    
    while (true) {
        // Handle sensor readings
        SensorTools::loop();
        
        // Handle system monitoring
        SystemTools::loop();
        
        vTaskDelay(100 / portTICK_PERIOD_MS);
    }
}

void showBootScreen() {
    // Clear screen with dark background
    TFT_eSPI tft;
    tft.fillScreen(TFT_BLACK);
    
    // Draw logo/title
    tft.setTextColor(TFT_CYAN, TFT_BLACK);
    tft.setTextSize(3);
    tft.drawString("ESP32 CYD", 40, 40);
    
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextSize(2);
    tft.drawString("MCP Server", 60, 80);
    
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.setTextSize(1);
    tft.drawString("Version " + String(MCP_VERSION), 80, 120);
    
    // Progress bar
    tft.drawRect(20, 180, 200, 20, TFT_WHITE);
    tft.fillRect(22, 182, 50, 16, TFT_GREEN);
    
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("Initializing...", 70, 210);
}

void showMainScreen() {
    TFT_eSPI tft;
    tft.fillScreen(TFT_BLACK);
    
    // Status bar
    tft.fillRect(0, 0, 240, 30, TFT_NAVY);
    tft.setTextColor(TFT_WHITE, TFT_NAVY);
    tft.setTextSize(1);
    tft.drawString("ESP32-CYD MCP", 5, 10);
    
    // Main area
    tft.setTextColor(TFT_GREEN, TFT_BLACK);
    tft.setTextSize(2);
    tft.drawString("MCP Server", 50, 50);
    
    // Show IP address if connected
    if (WiFi.isConnected()) {
        tft.setTextColor(TFT_CYAN, TFT_BLACK);
        tft.setTextSize(1);
        tft.drawString("IP: " + WiFi.localIP().toString(), 10, 90);
        tft.drawString("WS Port: " + String(MCP_WEBSOCKET_PORT), 10, 105);
        tft.drawString("HTTP Port: " + String(MCP_SERVER_PORT), 10, 120);
    } else {
        tft.setTextColor(TFT_YELLOW, TFT_BLACK);
        tft.setTextSize(1);
        tft.drawString("WiFi: Not Connected", 10, 90);
        tft.drawString("AP: " + String(WIFI_AP_SSID), 10, 105);
    }
    
    // System info
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("Clients: " + String(mcpServer.getClientCount()), 10, 150);
    tft.drawString("Memory: " + String(ESP.getFreeHeap() / 1024) + "KB free", 10, 165);
    
    // Instructions
    tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
    tft.drawString("Touch screen for menu", 40, 280);
    
    // Tool counts
    JsonDocument tools = mcpServer.listTools();
    tft.drawString("Tools: " + String(tools["tools"].as<JsonArray>().size()), 10, 180);
}

void updateStatusBar() {
    TFT_eSPI tft;
    
    // Update time
    if (WiFi.isConnected()) {
        tft.fillRect(160, 0, 80, 30, TFT_NAVY);
        tft.setTextColor(TFT_WHITE, TFT_NAVY);
        tft.setTextSize(1);
        
        // Get current time
        JsonDocument params;
        params["format"] = "local";
        JsonDocument timeResult = NetworkTools::getTime(params);
        
        if (timeResult["success"]) {
            String time = String(timeResult["hours"].as<int>()) + ":" + 
                         String(timeResult["minutes"].as<int>());
            tft.drawString(time, 180, 10);
        }
    }
    
    // Update WiFi signal
    if (WiFi.isConnected()) {
        int rssi = WiFi.RSSI();
        uint16_t color = TFT_GREEN;
        if (rssi < -80) color = TFT_RED;
        else if (rssi < -60) color = TFT_YELLOW;
        
        tft.fillRect(140, 5, 15, 20, TFT_NAVY);
        
        // Draw signal bars
        for (int i = 0; i < 4; i++) {
            if (rssi > -90 + (i * 20)) {
                tft.fillRect(140 + i * 4, 20 - i * 5, 3, 5 + i * 5, color);
            }
        }
    }
}

void handleTouchInput() {
    static bool wasPressed = false;
    TouchPoint touch = TouchTools::getCalibratedTouch();
    
    if (touch.touched && !wasPressed) {
        // Touch started
        wasPressed = true;
        
        // Check if touch is in specific areas
        if (touch.y < 30) {
            // Status bar touched - could show menu
            Serial.println("Status bar touched");
        } else if (touch.y > 250) {
            // Bottom area - could show tools menu
            Serial.println("Bottom area touched");
            
            // Example: Toggle display brightness
            static uint8_t brightness = 255;
            brightness = (brightness == 255) ? 128 : 255;
            JsonDocument params;
            params["level"] = brightness;
            DisplayTools::setBrightness(params);
        }
    } else if (!touch.touched && wasPressed) {
        // Touch ended
        wasPressed = false;
    }
}