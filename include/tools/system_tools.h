#ifndef SYSTEM_TOOLS_H
#define SYSTEM_TOOLS_H

#include <Arduino.h>
#include "mcp_server.h"
#include <esp_system.h>
#include <esp_chip_info.h>
#include <soc/soc.h>
#include <soc/rtc_cntl_reg.h>

struct SystemInfo {
    String chipModel;
    uint8_t chipRevision;
    uint8_t cores;
    uint32_t heapSize;
    uint32_t freeHeap;
    uint32_t minFreeHeap;
    uint32_t psramSize;
    uint32_t freePsram;
    float cpuFreqMHz;
    float cpuTemp;
    uint32_t uptime;
    String resetReason;
};

struct TaskInfo {
    String name;
    uint32_t stackHighWaterMark;
    UBaseType_t priority;
    eTaskState state;
};

class SystemTools {
private:
    static unsigned long bootTime;
    static bool sleepEnabled;
    static uint32_t sleepDuration;
    static bool performanceMode;
    
public:
    static void init();
    static void registerTools();
    static void loop();
    
    // Tool handlers
    static JsonDocument getSystemInfo(const JsonDocument& params);
    static JsonDocument restart(const JsonDocument& params);
    static JsonDocument sleep(const JsonDocument& params);
    static JsonDocument getMemoryInfo(const JsonDocument& params);
    static JsonDocument getTaskInfo(const JsonDocument& params);
    static JsonDocument setCPUFrequency(const JsonDocument& params);
    static JsonDocument getResetReason(const JsonDocument& params);
    static JsonDocument enableWatchdog(const JsonDocument& params);
    static JsonDocument feedWatchdog(const JsonDocument& params);
    static JsonDocument getVoltages(const JsonDocument& params);
    static JsonDocument setPerformanceMode(const JsonDocument& params);
    static JsonDocument getLogLevel(const JsonDocument& params);
    static JsonDocument setLogLevel(const JsonDocument& params);
    static JsonDocument getVersion(const JsonDocument& params);
    static JsonDocument factoryReset(const JsonDocument& params);
    static JsonDocument getBootCount(const JsonDocument& params);
    static JsonDocument enableBrownoutDetection(const JsonDocument& params);
    
    // Helper functions
    static SystemInfo collectSystemInfo();
    static String getResetReasonString();
    static String getTaskStateString(eTaskState state);
    static float getCPUTemperature();
    static void enterDeepSleep(uint32_t seconds);
    static void enterLightSleep(uint32_t seconds);
};

#endif // SYSTEM_TOOLS_H