#include "tools/system_tools.h"
#include "config.h"
#include <Preferences.h>
#include <esp_log.h>
#include <esp_task_wdt.h>
#include <driver/adc.h>
#include <esp32/rom/rtc.h>

unsigned long SystemTools::bootTime = 0;
bool SystemTools::sleepEnabled = false;
uint32_t SystemTools::sleepDuration = 0;
bool SystemTools::performanceMode = false;

static Preferences preferences;
static const char* TAG = "SystemTools";

void SystemTools::init() {
    bootTime = millis();
    
    // Initialize preferences
    preferences.begin("system", false);
    
    // Read boot count
    uint32_t bootCount = preferences.getUInt("bootCount", 0);
    preferences.putUInt("bootCount", bootCount + 1);
    
    // Log system info at startup
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);
    
    ESP_LOGI(TAG, "ESP32 Chip: %d cores, WiFi%s%s, rev %d", 
             chip_info.cores,
             (chip_info.features & CHIP_FEATURE_BT) ? "/BT" : "",
             (chip_info.features & CHIP_FEATURE_BLE) ? "/BLE" : "",
             chip_info.revision);
    
    ESP_LOGI(TAG, "Free heap: %d bytes", esp_get_free_heap_size());
    ESP_LOGI(TAG, "Boot count: %d", bootCount + 1);
}

void SystemTools::registerTools() {
    // Get system info tool
    JsonDocument infoParams;
    mcpServer.registerTool("system.info", "Get comprehensive system information", infoParams, getSystemInfo);
    
    // Restart tool
    JsonDocument restartParams;
    restartParams["delay"]["type"] = "integer";
    restartParams["delay"]["default"] = 1000;
    restartParams["delay"]["description"] = "Delay before restart in milliseconds";
    mcpServer.registerTool("system.restart", "Restart the ESP32", restartParams, restart);
    
    // Sleep tool
    JsonDocument sleepParams;
    sleepParams["duration"]["type"] = "integer";
    sleepParams["duration"]["required"] = true;
    sleepParams["duration"]["description"] = "Sleep duration in seconds";
    sleepParams["mode"]["type"] = "string";
    sleepParams["mode"]["enum"] = JsonArray();
    sleepParams["mode"]["enum"].add("deep");
    sleepParams["mode"]["enum"].add("light");
    sleepParams["mode"]["default"] = "deep";
    sleepParams["wakeupPin"]["type"] = "integer";
    sleepParams["wakeupPin"]["description"] = "GPIO pin for wake up (optional)";
    mcpServer.registerTool("system.sleep", "Put ESP32 into sleep mode", sleepParams, sleep);
    
    // Memory info tool
    JsonDocument memParams;
    mcpServer.registerTool("system.memory", "Get detailed memory information", memParams, getMemoryInfo);
    
    // Task info tool
    JsonDocument taskParams;
    taskParams["detailed"]["type"] = "boolean";
    taskParams["detailed"]["default"] = false;
    mcpServer.registerTool("system.tasks", "Get FreeRTOS task information", taskParams, getTaskInfo);
    
    // CPU frequency tool
    JsonDocument cpuParams;
    cpuParams["frequency"]["type"] = "integer";
    cpuParams["frequency"]["required"] = true;
    cpuParams["frequency"]["enum"] = JsonArray();
    cpuParams["frequency"]["enum"].add(80);
    cpuParams["frequency"]["enum"].add(160);
    cpuParams["frequency"]["enum"].add(240);
    mcpServer.registerTool("system.setCPUFrequency", "Set CPU frequency in MHz", cpuParams, setCPUFrequency);
    
    // Reset reason tool
    JsonDocument resetParams;
    mcpServer.registerTool("system.resetReason", "Get last reset reason", resetParams, getResetReason);
    
    // Watchdog enable tool
    JsonDocument wdtEnableParams;
    wdtEnableParams["timeout"]["type"] = "integer";
    wdtEnableParams["timeout"]["required"] = true;
    wdtEnableParams["timeout"]["minimum"] = 1;
    wdtEnableParams["timeout"]["maximum"] = 3600;
    wdtEnableParams["timeout"]["description"] = "Watchdog timeout in seconds";
    mcpServer.registerTool("system.enableWatchdog", "Enable watchdog timer", wdtEnableParams, enableWatchdog);
    
    // Watchdog feed tool
    JsonDocument wdtFeedParams;
    mcpServer.registerTool("system.feedWatchdog", "Feed the watchdog timer", wdtFeedParams, feedWatchdog);
    
    // Get voltages tool
    JsonDocument voltageParams;
    mcpServer.registerTool("system.voltages", "Get system voltages", voltageParams, getVoltages);
    
    // Performance mode tool
    JsonDocument perfParams;
    perfParams["enabled"]["type"] = "boolean";
    perfParams["enabled"]["required"] = true;
    mcpServer.registerTool("system.performanceMode", "Enable/disable performance mode", perfParams, setPerformanceMode);
    
    // Get log level tool
    JsonDocument getLogParams;
    mcpServer.registerTool("system.getLogLevel", "Get current log level", getLogParams, getLogLevel);
    
    // Set log level tool
    JsonDocument setLogParams;
    setLogParams["level"]["type"] = "string";
    setLogParams["level"]["required"] = true;
    setLogParams["level"]["enum"] = JsonArray();
    setLogParams["level"]["enum"].add("none");
    setLogParams["level"]["enum"].add("error");
    setLogParams["level"]["enum"].add("warn");
    setLogParams["level"]["enum"].add("info");
    setLogParams["level"]["enum"].add("debug");
    setLogParams["level"]["enum"].add("verbose");
    mcpServer.registerTool("system.setLogLevel", "Set log level", setLogParams, setLogLevel);
    
    // Get version tool
    JsonDocument versionParams;
    mcpServer.registerTool("system.version", "Get firmware version information", versionParams, getVersion);
    
    // Factory reset tool
    JsonDocument factoryParams;
    factoryParams["confirm"]["type"] = "boolean";
    factoryParams["confirm"]["required"] = true;
    factoryParams["confirm"]["description"] = "Must be true to confirm factory reset";
    mcpServer.registerTool("system.factoryReset", "Perform factory reset", factoryParams, factoryReset);
    
    // Get boot count tool
    JsonDocument bootParams;
    mcpServer.registerTool("system.bootCount", "Get number of boots", bootParams, getBootCount);
    
    // Brownout detection tool
    JsonDocument brownoutParams;
    brownoutParams["enabled"]["type"] = "boolean";
    brownoutParams["enabled"]["required"] = true;
    mcpServer.registerTool("system.brownoutDetection", "Enable/disable brownout detection", brownoutParams, enableBrownoutDetection);
}

void SystemTools::loop() {
    // Check if we need to enter sleep mode
    if (sleepEnabled && millis() > sleepDuration) {
        enterDeepSleep(sleepDuration / 1000);
    }
}

JsonDocument SystemTools::getSystemInfo(const JsonDocument& params) {
    SystemInfo info = collectSystemInfo();
    
    JsonDocument result;
    result["chip"]["model"] = info.chipModel;
    result["chip"]["revision"] = info.chipRevision;
    result["chip"]["cores"] = info.cores;
    result["chip"]["features"]["wifi"] = true;
    result["chip"]["features"]["bluetooth"] = true;
    result["chip"]["features"]["ble"] = true;
    
    result["memory"]["total"] = info.heapSize;
    result["memory"]["free"] = info.freeHeap;
    result["memory"]["minFree"] = info.minFreeHeap;
    result["memory"]["used"] = info.heapSize - info.freeHeap;
    result["memory"]["percentage"] = ((info.heapSize - info.freeHeap) * 100) / info.heapSize;
    
    if (info.psramSize > 0) {
        result["psram"]["total"] = info.psramSize;
        result["psram"]["free"] = info.freePsram;
        result["psram"]["used"] = info.psramSize - info.freePsram;
    }
    
    result["cpu"]["frequency"] = info.cpuFreqMHz;
    result["cpu"]["temperature"] = info.cpuTemp;
    
    result["uptime"]["seconds"] = info.uptime / 1000;
    result["uptime"]["formatted"] = String(info.uptime / 86400000) + "d " + 
                                   String((info.uptime % 86400000) / 3600000) + "h " +
                                   String((info.uptime % 3600000) / 60000) + "m";
    
    result["resetReason"] = info.resetReason;
    result["performanceMode"] = performanceMode;
    
    return result;
}

JsonDocument SystemTools::restart(const JsonDocument& params) {
    int delay = params["delay"] | 1000;
    
    JsonDocument result;
    result["success"] = true;
    result["message"] = "Restarting in " + String(delay) + "ms";
    
    // Send response before restarting
    mcpServer.broadcastNotification("system.restarting", result);
    
    ::delay(delay);
    ESP.restart();
    
    return result;
}

JsonDocument SystemTools::sleep(const JsonDocument& params) {
    uint32_t duration = params["duration"];
    String mode = params["mode"] | "deep";
    int wakeupPin = params["wakeupPin"] | -1;
    
    JsonDocument result;
    result["success"] = true;
    result["mode"] = mode;
    result["duration"] = duration;
    
    if (wakeupPin >= 0) {
        esp_sleep_enable_ext0_wakeup((gpio_num_t)wakeupPin, 1);
        result["wakeupPin"] = wakeupPin;
    }
    
    if (mode == "deep") {
        result["message"] = "Entering deep sleep";
        mcpServer.broadcastNotification("system.sleep", result);
        delay(100);
        enterDeepSleep(duration);
    } else {
        result["message"] = "Entering light sleep";
        mcpServer.broadcastNotification("system.sleep", result);
        delay(100);
        enterLightSleep(duration);
    }
    
    return result;
}

JsonDocument SystemTools::getMemoryInfo(const JsonDocument& params) {
    JsonDocument result;
    
    // Heap memory
    result["heap"]["total"] = ESP.getHeapSize();
    result["heap"]["free"] = ESP.getFreeHeap();
    result["heap"]["minFree"] = ESP.getMinFreeHeap();
    result["heap"]["maxAlloc"] = ESP.getMaxAllocHeap();
    result["heap"]["used"] = ESP.getHeapSize() - ESP.getFreeHeap();
    result["heap"]["fragmentation"] = 100 - (ESP.getMaxAllocHeap() * 100 / ESP.getFreeHeap());
    
    // PSRAM
    if (ESP.getPsramSize() > 0) {
        result["psram"]["total"] = ESP.getPsramSize();
        result["psram"]["free"] = ESP.getFreePsram();
        result["psram"]["used"] = ESP.getPsramSize() - ESP.getFreePsram();
    }
    
    // Flash
    result["flash"]["size"] = ESP.getFlashChipSize();
    result["flash"]["speed"] = ESP.getFlashChipSpeed();
    result["flash"]["mode"] = ESP.getFlashChipMode();
    
    // Sketch space
    result["sketch"]["size"] = ESP.getSketchSize();
    result["sketch"]["freeSpace"] = ESP.getFreeSketchSpace();
    result["sketch"]["md5"] = ESP.getSketchMD5();
    
    return result;
}

JsonDocument SystemTools::getTaskInfo(const JsonDocument& params) {
    bool detailed = params["detailed"] | false;
    
    JsonDocument result;
    JsonArray tasks = result.createNestedArray("tasks");
    
    // Get number of tasks
    UBaseType_t taskCount = uxTaskGetNumberOfTasks();
    result["count"] = taskCount;
    
    if (detailed) {
        // Get detailed task info
        TaskStatus_t *taskStatusArray = (TaskStatus_t *)pvPortMalloc(taskCount * sizeof(TaskStatus_t));
        if (taskStatusArray != NULL) {
            uint32_t totalRunTime;
            taskCount = uxTaskGetSystemState(taskStatusArray, taskCount, &totalRunTime);
            
            for (UBaseType_t i = 0; i < taskCount; i++) {
                JsonObject task = tasks.createNestedObject();
                task["name"] = taskStatusArray[i].pcTaskName;
                task["number"] = taskStatusArray[i].xTaskNumber;
                task["state"] = getTaskStateString(taskStatusArray[i].eCurrentState);
                task["priority"] = taskStatusArray[i].uxCurrentPriority;
                task["stackHighWaterMark"] = taskStatusArray[i].usStackHighWaterMark;
                task["runtime"] = taskStatusArray[i].ulRunTimeCounter;
                if (totalRunTime > 0) {
                    task["cpuPercent"] = (taskStatusArray[i].ulRunTimeCounter * 100) / totalRunTime;
                }
            }
            
            vPortFree(taskStatusArray);
        }
    } else {
        // Basic task info
        JsonObject task = tasks.createNestedObject();
        task["name"] = "Current Task";
        task["stackHighWaterMark"] = uxTaskGetStackHighWaterMark(NULL);
        task["priority"] = uxTaskPriorityGet(NULL);
    }
    
    return result;
}

JsonDocument SystemTools::setCPUFrequency(const JsonDocument& params) {
    uint32_t frequency = params["frequency"];
    
    setCpuFrequencyMhz(frequency);
    
    JsonDocument result;
    result["success"] = true;
    result["frequency"] = getCpuFrequencyMhz();
    result["apb"] = getApbFrequency() / 1000000;
    
    return result;
}

JsonDocument SystemTools::getResetReason(const JsonDocument& params) {
    JsonDocument result;
    result["reason"] = getResetReasonString();
    result["core0"] = rtc_get_reset_reason(0);
    result["core1"] = rtc_get_reset_reason(1);
    
    return result;
}

JsonDocument SystemTools::enableWatchdog(const JsonDocument& params) {
    uint32_t timeout = params["timeout"];
    
    esp_task_wdt_init(timeout, true);
    esp_task_wdt_add(NULL);
    
    JsonDocument result;
    result["success"] = true;
    result["timeout"] = timeout;
    result["enabled"] = true;
    
    return result;
}

JsonDocument SystemTools::feedWatchdog(const JsonDocument& params) {
    esp_task_wdt_reset();
    
    JsonDocument result;
    result["success"] = true;
    result["fed"] = true;
    
    return result;
}

JsonDocument SystemTools::getVoltages(const JsonDocument& params) {
    JsonDocument result;
    
    // Read internal reference voltage
    adc_power_acquire();
    int vref = 1100; // Default vref
    esp_adc_cal_characteristics_t adc_chars;
    esp_adc_cal_characterize(ADC_UNIT_1, ADC_ATTEN_DB_11, ADC_WIDTH_BIT_12, vref, &adc_chars);
    
    result["vref"] = adc_chars.vref;
    result["vdd33"] = 3.3;
    
    adc_power_release();
    
    return result;
}

JsonDocument SystemTools::setPerformanceMode(const JsonDocument& params) {
    performanceMode = params["enabled"];
    
    if (performanceMode) {
        setCpuFrequencyMhz(240);
        // Could also adjust other performance settings
    } else {
        setCpuFrequencyMhz(160);
    }
    
    JsonDocument result;
    result["success"] = true;
    result["enabled"] = performanceMode;
    result["cpuFrequency"] = getCpuFrequencyMhz();
    
    return result;
}

JsonDocument SystemTools::getLogLevel(const JsonDocument& params) {
    JsonDocument result;
    esp_log_level_t level = esp_log_level_get("*");
    
    switch (level) {
        case ESP_LOG_NONE: result["level"] = "none"; break;
        case ESP_LOG_ERROR: result["level"] = "error"; break;
        case ESP_LOG_WARN: result["level"] = "warn"; break;
        case ESP_LOG_INFO: result["level"] = "info"; break;
        case ESP_LOG_DEBUG: result["level"] = "debug"; break;
        case ESP_LOG_VERBOSE: result["level"] = "verbose"; break;
        default: result["level"] = "unknown";
    }
    
    return result;
}

JsonDocument SystemTools::setLogLevel(const JsonDocument& params) {
    String level = params["level"];
    esp_log_level_t espLevel = ESP_LOG_INFO;
    
    if (level == "none") espLevel = ESP_LOG_NONE;
    else if (level == "error") espLevel = ESP_LOG_ERROR;
    else if (level == "warn") espLevel = ESP_LOG_WARN;
    else if (level == "info") espLevel = ESP_LOG_INFO;
    else if (level == "debug") espLevel = ESP_LOG_DEBUG;
    else if (level == "verbose") espLevel = ESP_LOG_VERBOSE;
    
    esp_log_level_set("*", espLevel);
    
    JsonDocument result;
    result["success"] = true;
    result["level"] = level;
    
    return result;
}

JsonDocument SystemTools::getVersion(const JsonDocument& params) {
    JsonDocument result;
    result["firmware"]["version"] = MCP_VERSION;
    result["firmware"]["name"] = MCP_SERVER_NAME;
    result["firmware"]["buildDate"] = __DATE__;
    result["firmware"]["buildTime"] = __TIME__;
    
    result["sdk"]["version"] = ESP.getSdkVersion();
    result["arduino"]["version"] = ARDUINO;
    
    result["board"]["model"] = "ESP32-CYD";
    result["board"]["variant"] = "ESP32-2432S028R";
    
    return result;
}

JsonDocument SystemTools::factoryReset(const JsonDocument& params) {
    bool confirm = params["confirm"] | false;
    
    if (!confirm) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Must confirm factory reset";
        return result;
    }
    
    // Clear all preferences
    preferences.clear();
    preferences.end();
    
    // Clear WiFi credentials
    WiFi.disconnect(true, true);
    
    JsonDocument result;
    result["success"] = true;
    result["message"] = "Factory reset complete. Restarting...";
    
    mcpServer.broadcastNotification("system.factoryReset", result);
    delay(1000);
    ESP.restart();
    
    return result;
}

JsonDocument SystemTools::getBootCount(const JsonDocument& params) {
    uint32_t bootCount = preferences.getUInt("bootCount", 0);
    
    JsonDocument result;
    result["count"] = bootCount;
    result["firstBoot"] = (bootCount == 1);
    
    return result;
}

JsonDocument SystemTools::enableBrownoutDetection(const JsonDocument& params) {
    bool enabled = params["enabled"];
    
    if (enabled) {
        WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 1);
    } else {
        WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
    }
    
    JsonDocument result;
    result["success"] = true;
    result["enabled"] = enabled;
    
    return result;
}

SystemInfo SystemTools::collectSystemInfo() {
    SystemInfo info;
    
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);
    
    switch (chip_info.model) {
        case CHIP_ESP32: info.chipModel = "ESP32"; break;
        case CHIP_ESP32S2: info.chipModel = "ESP32-S2"; break;
        case CHIP_ESP32S3: info.chipModel = "ESP32-S3"; break;
        case CHIP_ESP32C3: info.chipModel = "ESP32-C3"; break;
        default: info.chipModel = "Unknown";
    }
    
    info.chipRevision = chip_info.revision;
    info.cores = chip_info.cores;
    info.heapSize = ESP.getHeapSize();
    info.freeHeap = ESP.getFreeHeap();
    info.minFreeHeap = ESP.getMinFreeHeap();
    info.psramSize = ESP.getPsramSize();
    info.freePsram = ESP.getFreePsram();
    info.cpuFreqMHz = getCpuFrequencyMhz();
    info.cpuTemp = getCPUTemperature();
    info.uptime = millis();
    info.resetReason = getResetReasonString();
    
    return info;
}

String SystemTools::getResetReasonString() {
    RESET_REASON reason = rtc_get_reset_reason(0);
    
    switch (reason) {
        case POWERON_RESET: return "Power-on reset";
        case SW_RESET: return "Software reset";
        case OWDT_RESET: return "Legacy watch dog reset";
        case DEEPSLEEP_RESET: return "Deep sleep reset";
        case SDIO_RESET: return "SDIO reset";
        case TG0WDT_SYS_RESET: return "Timer Group0 Watch dog reset";
        case TG1WDT_SYS_RESET: return "Timer Group1 Watch dog reset";
        case RTCWDT_SYS_RESET: return "RTC Watch dog reset";
        case INTRUSION_RESET: return "Intrusion reset";
        case TGWDT_CPU_RESET: return "Timer Group CPU reset";
        case SW_CPU_RESET: return "Software CPU reset";
        case RTCWDT_CPU_RESET: return "RTC Watch dog CPU reset";
        case EXT_CPU_RESET: return "External CPU reset";
        case RTCWDT_BROWN_OUT_RESET: return "Brown-out reset";
        case RTCWDT_RTC_RESET: return "RTC Watch dog RTC reset";
        default: return "Unknown reset reason";
    }
}

String SystemTools::getTaskStateString(eTaskState state) {
    switch (state) {
        case eRunning: return "Running";
        case eReady: return "Ready";
        case eBlocked: return "Blocked";
        case eSuspended: return "Suspended";
        case eDeleted: return "Deleted";
        default: return "Unknown";
    }
}

float SystemTools::getCPUTemperature() {
    // ESP32 internal temperature sensor
    return temperatureRead();
}

void SystemTools::enterDeepSleep(uint32_t seconds) {
    esp_sleep_enable_timer_wakeup(seconds * 1000000ULL);
    esp_deep_sleep_start();
}

void SystemTools::enterLightSleep(uint32_t seconds) {
    esp_sleep_enable_timer_wakeup(seconds * 1000000ULL);
    esp_light_sleep_start();
}