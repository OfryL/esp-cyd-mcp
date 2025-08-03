#ifndef CONFIG_H
#define CONFIG_H

// WiFi Configuration
#define WIFI_AP_SSID "ESP_CYD_MCP"
#define WIFI_AP_PASSWORD "esp32cydmcp"
#define WIFI_HOSTNAME "esp-cyd-mcp"

// MCP Server Configuration
#define MCP_SERVER_PORT 3000
#define MCP_WEBSOCKET_PORT 3001
#define MCP_VERSION "1.0.0"
#define MCP_SERVER_NAME "ESP32 CYD MCP Server"

// Display Configuration
#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 320
#define BACKLIGHT_PIN 21
#define DEFAULT_BRIGHTNESS 255

// Touch Configuration
#define TOUCH_CS 33
#define TOUCH_IRQ 36
#define TOUCH_CALIBRATION_FILE "/touch_calibration.txt"

// SD Card Configuration
#define SD_CS 5
#define SD_MOUNT_POINT "/sd"

// GPIO Pins available for user
#define USER_GPIO_PINS {0, 4, 16, 17, 18, 19, 22, 23, 25, 26, 27, 32, 35}
#define NUM_USER_GPIO_PINS 13

// Buzzer Configuration
#define BUZZER_PIN 26
#define BUZZER_CHANNEL 0

// RGB LED Configuration (if available)
#define RGB_LED_PIN 4
#define RGB_LED_COUNT 1

// System Configuration
#define SERIAL_BAUD_RATE 115200
#define TASK_STACK_SIZE 4096
#define JSON_BUFFER_SIZE 4096
#define MAX_CLIENTS 5

// File System Configuration
#define SPIFFS_MOUNT_POINT "/spiffs"
#define MAX_FILE_SIZE 1048576 // 1MB

// Sensor Configuration
#define TEMPERATURE_SENSOR_PIN 34
#define LIGHT_SENSOR_PIN 35

#endif // CONFIG_H