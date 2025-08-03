#ifndef NETWORK_TOOLS_H
#define NETWORK_TOOLS_H

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <HTTPClient.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include "mcp_server.h"

struct NetworkInfo {
    String ssid;
    String ip;
    String mac;
    int8_t rssi;
    uint8_t channel;
    bool connected;
};

class NetworkTools {
private:
    static WiFiManager wifiManager;
    static WiFiUDP ntpUDP;
    static NTPClient timeClient;
    static bool apMode;
    static unsigned long lastScanTime;
    static std::vector<WiFiNetwork> scannedNetworks;
    
public:
    static void init();
    static void registerTools();
    static void loop();
    
    // Tool handlers
    static JsonDocument getNetworkStatus(const JsonDocument& params);
    static JsonDocument connectWiFi(const JsonDocument& params);
    static JsonDocument disconnectWiFi(const JsonDocument& params);
    static JsonDocument scanNetworks(const JsonDocument& params);
    static JsonDocument startAP(const JsonDocument& params);
    static JsonDocument stopAP(const JsonDocument& params);
    static JsonDocument httpRequest(const JsonDocument& params);
    static JsonDocument ping(const JsonDocument& params);
    static JsonDocument getTime(const JsonDocument& params);
    static JsonDocument updateTime(const JsonDocument& params);
    static JsonDocument getMDNS(const JsonDocument& params);
    static JsonDocument setMDNS(const JsonDocument& params);
    static JsonDocument getMAC(const JsonDocument& params);
    static JsonDocument getIP(const JsonDocument& params);
    static JsonDocument getDNS(const JsonDocument& params);
    static JsonDocument setDNS(const JsonDocument& params);
    
    // Helper functions
    static NetworkInfo getCurrentNetworkInfo();
    static String getEncryptionTypeStr(wifi_auth_mode_t encryptionType);
    static bool isConnected();
    static void onWiFiEvent(WiFiEvent_t event);
};

#endif // NETWORK_TOOLS_H