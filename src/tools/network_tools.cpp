#include "tools/network_tools.h"
#include "config.h"
#include <ESPmDNS.h>
#include <Ping.h>

WiFiManager NetworkTools::wifiManager;
WiFiUDP NetworkTools::ntpUDP;
NTPClient NetworkTools::timeClient(ntpUDP, "pool.ntp.org", 0, 60000);
bool NetworkTools::apMode = false;
unsigned long NetworkTools::lastScanTime = 0;
std::vector<WiFiNetwork> NetworkTools::scannedNetworks;

struct WiFiNetwork {
    String ssid;
    int32_t rssi;
    uint8_t encryptionType;
    uint8_t channel;
    String bssid;
};

void NetworkTools::init() {
    WiFi.mode(WIFI_STA);
    WiFi.onEvent(onWiFiEvent);
    
    // Try to connect using saved credentials
    wifiManager.setConfigPortalTimeout(180);
    wifiManager.autoConnect(WIFI_AP_SSID, WIFI_AP_PASSWORD);
    
    if (WiFi.isConnected()) {
        timeClient.begin();
        MDNS.begin(WIFI_HOSTNAME);
    }
}

void NetworkTools::registerTools() {
    // Network status tool
    JsonDocument statusParams;
    mcpServer.registerTool("network.status", "Get current network status", statusParams, getNetworkStatus);
    
    // Connect WiFi tool
    JsonDocument connectParams;
    connectParams["ssid"]["type"] = "string";
    connectParams["ssid"]["required"] = true;
    connectParams["password"]["type"] = "string";
    connectParams["password"]["required"] = true;
    connectParams["timeout"]["type"] = "integer";
    connectParams["timeout"]["default"] = 30000;
    mcpServer.registerTool("network.connect", "Connect to WiFi network", connectParams, connectWiFi);
    
    // Disconnect WiFi tool
    JsonDocument disconnectParams;
    mcpServer.registerTool("network.disconnect", "Disconnect from WiFi", disconnectParams, disconnectWiFi);
    
    // Scan networks tool
    JsonDocument scanParams;
    scanParams["showHidden"]["type"] = "boolean";
    scanParams["showHidden"]["default"] = false;
    mcpServer.registerTool("network.scan", "Scan for available WiFi networks", scanParams, scanNetworks);
    
    // Start AP tool
    JsonDocument apParams;
    apParams["ssid"]["type"] = "string";
    apParams["ssid"]["default"] = WIFI_AP_SSID;
    apParams["password"]["type"] = "string";
    apParams["password"]["default"] = WIFI_AP_PASSWORD;
    apParams["channel"]["type"] = "integer";
    apParams["channel"]["default"] = 1;
    apParams["hidden"]["type"] = "boolean";
    apParams["hidden"]["default"] = false;
    apParams["maxConnections"]["type"] = "integer";
    apParams["maxConnections"]["default"] = 4;
    mcpServer.registerTool("network.startAP", "Start WiFi access point", apParams, startAP);
    
    // Stop AP tool
    JsonDocument stopAPParams;
    mcpServer.registerTool("network.stopAP", "Stop WiFi access point", stopAPParams, stopAP);
    
    // HTTP request tool
    JsonDocument httpParams;
    httpParams["url"]["type"] = "string";
    httpParams["url"]["required"] = true;
    httpParams["method"]["type"] = "string";
    httpParams["method"]["default"] = "GET";
    httpParams["method"]["enum"] = JsonArray();
    httpParams["method"]["enum"].add("GET");
    httpParams["method"]["enum"].add("POST");
    httpParams["method"]["enum"].add("PUT");
    httpParams["method"]["enum"].add("DELETE");
    httpParams["headers"]["type"] = "object";
    httpParams["body"]["type"] = "string";
    httpParams["timeout"]["type"] = "integer";
    httpParams["timeout"]["default"] = 5000;
    mcpServer.registerTool("network.httpRequest", "Make HTTP request", httpParams, httpRequest);
    
    // Ping tool
    JsonDocument pingParams;
    pingParams["host"]["type"] = "string";
    pingParams["host"]["required"] = true;
    pingParams["count"]["type"] = "integer";
    pingParams["count"]["default"] = 4;
    pingParams["timeout"]["type"] = "integer";
    pingParams["timeout"]["default"] = 1000;
    mcpServer.registerTool("network.ping", "Ping a host", pingParams, ping);
    
    // Get time tool
    JsonDocument timeParams;
    timeParams["format"]["type"] = "string";
    timeParams["format"]["enum"] = JsonArray();
    timeParams["format"]["enum"].add("unix");
    timeParams["format"]["enum"].add("iso");
    timeParams["format"]["enum"].add("local");
    timeParams["format"]["default"] = "iso";
    mcpServer.registerTool("network.getTime", "Get current time from NTP", timeParams, getTime);
    
    // Update time tool
    JsonDocument updateTimeParams;
    updateTimeParams["server"]["type"] = "string";
    updateTimeParams["server"]["default"] = "pool.ntp.org";
    updateTimeParams["timezone"]["type"] = "integer";
    updateTimeParams["timezone"]["default"] = 0;
    updateTimeParams["timezone"]["description"] = "Timezone offset in hours";
    mcpServer.registerTool("network.updateTime", "Update time from NTP server", updateTimeParams, updateTime);
    
    // Get MDNS tool
    JsonDocument mdnsParams;
    mcpServer.registerTool("network.getMDNS", "Get mDNS hostname", mdnsParams, getMDNS);
    
    // Set MDNS tool
    JsonDocument setMdnsParams;
    setMdnsParams["hostname"]["type"] = "string";
    setMdnsParams["hostname"]["required"] = true;
    mcpServer.registerTool("network.setMDNS", "Set mDNS hostname", setMdnsParams, setMDNS);
    
    // Get MAC tool
    JsonDocument macParams;
    mcpServer.registerTool("network.getMAC", "Get MAC address", macParams, getMAC);
    
    // Get IP tool
    JsonDocument ipParams;
    mcpServer.registerTool("network.getIP", "Get IP addresses", ipParams, getIP);
    
    // Get DNS tool
    JsonDocument dnsParams;
    mcpServer.registerTool("network.getDNS", "Get DNS servers", dnsParams, getDNS);
    
    // Set DNS tool
    JsonDocument setDnsParams;
    setDnsParams["primary"]["type"] = "string";
    setDnsParams["primary"]["required"] = true;
    setDnsParams["secondary"]["type"] = "string";
    mcpServer.registerTool("network.setDNS", "Set DNS servers", setDnsParams, setDNS);
}

void NetworkTools::loop() {
    if (WiFi.isConnected()) {
        timeClient.update();
    }
}

JsonDocument NetworkTools::getNetworkStatus(const JsonDocument& params) {
    NetworkInfo info = getCurrentNetworkInfo();
    
    JsonDocument result;
    result["connected"] = info.connected;
    result["ssid"] = info.ssid;
    result["ip"] = info.ip;
    result["mac"] = info.mac;
    result["rssi"] = info.rssi;
    result["channel"] = info.channel;
    result["apMode"] = apMode;
    
    if (info.connected) {
        result["gateway"] = WiFi.gatewayIP().toString();
        result["subnet"] = WiFi.subnetMask().toString();
        result["dns1"] = WiFi.dnsIP(0).toString();
        result["dns2"] = WiFi.dnsIP(1).toString();
        result["hostname"] = WiFi.getHostname();
        result["signalQuality"] = constrain(2 * (info.rssi + 100), 0, 100);
    }
    
    return result;
}

JsonDocument NetworkTools::connectWiFi(const JsonDocument& params) {
    String ssid = params["ssid"];
    String password = params["password"];
    unsigned long timeout = params["timeout"] | 30000;
    
    WiFi.disconnect();
    delay(100);
    
    WiFi.begin(ssid.c_str(), password.c_str());
    
    unsigned long startTime = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startTime < timeout) {
        delay(100);
    }
    
    JsonDocument result;
    result["success"] = (WiFi.status() == WL_CONNECTED);
    
    if (result["success"]) {
        result["ip"] = WiFi.localIP().toString();
        result["rssi"] = WiFi.RSSI();
        
        // Update NTP
        timeClient.begin();
        
        // Start mDNS
        MDNS.begin(WIFI_HOSTNAME);
    } else {
        result["error"] = "Connection failed";
        result["status"] = WiFi.status();
    }
    
    return result;
}

JsonDocument NetworkTools::disconnectWiFi(const JsonDocument& params) {
    WiFi.disconnect();
    
    JsonDocument result;
    result["success"] = true;
    result["disconnected"] = true;
    
    return result;
}

JsonDocument NetworkTools::scanNetworks(const JsonDocument& params) {
    bool showHidden = params["showHidden"] | false;
    
    int n = WiFi.scanNetworks(showHidden);
    
    JsonDocument result;
    JsonArray networks = result.createNestedArray("networks");
    
    for (int i = 0; i < n; i++) {
        JsonObject network = networks.createNestedObject();
        network["ssid"] = WiFi.SSID(i);
        network["rssi"] = WiFi.RSSI(i);
        network["channel"] = WiFi.channel(i);
        network["encryption"] = getEncryptionTypeStr(WiFi.encryptionType(i));
        network["bssid"] = WiFi.BSSIDstr(i);
        network["hidden"] = (WiFi.SSID(i).length() == 0);
    }
    
    result["count"] = n;
    result["timestamp"] = millis();
    
    return result;
}

JsonDocument NetworkTools::startAP(const JsonDocument& params) {
    String ssid = params["ssid"] | WIFI_AP_SSID;
    String password = params["password"] | WIFI_AP_PASSWORD;
    uint8_t channel = params["channel"] | 1;
    bool hidden = params["hidden"] | false;
    uint8_t maxConnections = params["maxConnections"] | 4;
    
    WiFi.mode(WIFI_AP_STA);
    
    bool success = WiFi.softAP(ssid.c_str(), password.c_str(), channel, hidden, maxConnections);
    
    if (success) {
        apMode = true;
    }
    
    JsonDocument result;
    result["success"] = success;
    result["ssid"] = ssid;
    result["ip"] = WiFi.softAPIP().toString();
    result["mac"] = WiFi.softAPmacAddress();
    
    return result;
}

JsonDocument NetworkTools::stopAP(const JsonDocument& params) {
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    apMode = false;
    
    JsonDocument result;
    result["success"] = true;
    result["stopped"] = true;
    
    return result;
}

JsonDocument NetworkTools::httpRequest(const JsonDocument& params) {
    String url = params["url"];
    String method = params["method"] | "GET";
    String body = params["body"] | "";
    int timeout = params["timeout"] | 5000;
    
    if (!WiFi.isConnected()) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Not connected to WiFi";
        return result;
    }
    
    HTTPClient http;
    http.setTimeout(timeout);
    http.begin(url);
    
    // Add headers if provided
    if (params.containsKey("headers")) {
        JsonObject headers = params["headers"].as<JsonObject>();
        for (JsonPair header : headers) {
            http.addHeader(header.key().c_str(), header.value().as<String>());
        }
    }
    
    int httpCode;
    if (method == "GET") {
        httpCode = http.GET();
    } else if (method == "POST") {
        httpCode = http.POST(body);
    } else if (method == "PUT") {
        httpCode = http.PUT(body);
    } else if (method == "DELETE") {
        httpCode = http.sendRequest("DELETE", body);
    }
    
    JsonDocument result;
    result["success"] = (httpCode > 0);
    result["statusCode"] = httpCode;
    
    if (httpCode > 0) {
        result["response"] = http.getString();
        result["contentLength"] = http.getSize();
    } else {
        result["error"] = http.errorToString(httpCode);
    }
    
    http.end();
    
    return result;
}

JsonDocument NetworkTools::ping(const JsonDocument& params) {
    String host = params["host"];
    int count = params["count"] | 4;
    int timeout = params["timeout"] | 1000;
    
    IPAddress ip;
    if (!WiFi.hostByName(host.c_str(), ip)) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Failed to resolve hostname";
        return result;
    }
    
    JsonDocument result;
    JsonArray pings = result.createNestedArray("pings");
    
    int successCount = 0;
    float totalTime = 0;
    
    for (int i = 0; i < count; i++) {
        unsigned long startTime = micros();
        bool success = Ping.ping(ip, 1);
        unsigned long endTime = micros();
        
        if (success) {
            successCount++;
            float time = (endTime - startTime) / 1000.0;
            totalTime += time;
            
            JsonObject pingResult = pings.createNestedObject();
            pingResult["success"] = true;
            pingResult["time"] = time;
            pingResult["seq"] = i + 1;
        } else {
            JsonObject pingResult = pings.createNestedObject();
            pingResult["success"] = false;
            pingResult["seq"] = i + 1;
        }
        
        delay(100);
    }
    
    result["host"] = host;
    result["ip"] = ip.toString();
    result["sent"] = count;
    result["received"] = successCount;
    result["loss"] = ((count - successCount) * 100) / count;
    if (successCount > 0) {
        result["avgTime"] = totalTime / successCount;
    }
    
    return result;
}

JsonDocument NetworkTools::getTime(const JsonDocument& params) {
    String format = params["format"] | "iso";
    
    if (!WiFi.isConnected()) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Not connected to WiFi";
        return result;
    }
    
    timeClient.update();
    
    JsonDocument result;
    result["success"] = true;
    
    if (format == "unix") {
        result["time"] = timeClient.getEpochTime();
    } else if (format == "iso") {
        result["time"] = timeClient.getFormattedTime();
        result["date"] = "2024-01-01"; // Would need full date calculation
    } else if (format == "local") {
        result["hours"] = timeClient.getHours();
        result["minutes"] = timeClient.getMinutes();
        result["seconds"] = timeClient.getSeconds();
        result["day"] = timeClient.getDay();
    }
    
    return result;
}

JsonDocument NetworkTools::updateTime(const JsonDocument& params) {
    String server = params["server"] | "pool.ntp.org";
    int timezone = params["timezone"] | 0;
    
    timeClient.end();
    timeClient.setTimeOffset(timezone * 3600);
    timeClient.setPoolServerName(server.c_str());
    timeClient.begin();
    timeClient.forceUpdate();
    
    JsonDocument result;
    result["success"] = true;
    result["server"] = server;
    result["timezone"] = timezone;
    result["time"] = timeClient.getFormattedTime();
    
    return result;
}

JsonDocument NetworkTools::getMDNS(const JsonDocument& params) {
    JsonDocument result;
    result["hostname"] = WiFi.getHostname();
    result["mdns"] = String(WiFi.getHostname()) + ".local";
    
    return result;
}

JsonDocument NetworkTools::setMDNS(const JsonDocument& params) {
    String hostname = params["hostname"];
    
    MDNS.end();
    WiFi.setHostname(hostname.c_str());
    bool success = MDNS.begin(hostname.c_str());
    
    JsonDocument result;
    result["success"] = success;
    result["hostname"] = hostname;
    result["mdns"] = hostname + ".local";
    
    return result;
}

JsonDocument NetworkTools::getMAC(const JsonDocument& params) {
    JsonDocument result;
    result["sta"] = WiFi.macAddress();
    result["ap"] = WiFi.softAPmacAddress();
    
    return result;
}

JsonDocument NetworkTools::getIP(const JsonDocument& params) {
    JsonDocument result;
    
    if (WiFi.isConnected()) {
        result["sta"]["ip"] = WiFi.localIP().toString();
        result["sta"]["gateway"] = WiFi.gatewayIP().toString();
        result["sta"]["subnet"] = WiFi.subnetMask().toString();
    }
    
    if (apMode) {
        result["ap"]["ip"] = WiFi.softAPIP().toString();
        result["ap"]["clients"] = WiFi.softAPgetStationNum();
    }
    
    return result;
}

JsonDocument NetworkTools::getDNS(const JsonDocument& params) {
    JsonDocument result;
    result["primary"] = WiFi.dnsIP(0).toString();
    result["secondary"] = WiFi.dnsIP(1).toString();
    
    return result;
}

JsonDocument NetworkTools::setDNS(const JsonDocument& params) {
    String primary = params["primary"];
    String secondary = params["secondary"] | "";
    
    IPAddress primaryIP;
    IPAddress secondaryIP;
    
    if (!primaryIP.fromString(primary)) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Invalid primary DNS address";
        return result;
    }
    
    if (secondary.length() > 0 && !secondaryIP.fromString(secondary)) {
        JsonDocument result;
        result["success"] = false;
        result["error"] = "Invalid secondary DNS address";
        return result;
    }
    
    WiFi.config(WiFi.localIP(), WiFi.gatewayIP(), WiFi.subnetMask(), primaryIP, secondaryIP);
    
    JsonDocument result;
    result["success"] = true;
    result["primary"] = primary;
    if (secondary.length() > 0) {
        result["secondary"] = secondary;
    }
    
    return result;
}

NetworkInfo NetworkTools::getCurrentNetworkInfo() {
    NetworkInfo info;
    info.connected = WiFi.isConnected();
    
    if (info.connected) {
        info.ssid = WiFi.SSID();
        info.ip = WiFi.localIP().toString();
        info.mac = WiFi.macAddress();
        info.rssi = WiFi.RSSI();
        info.channel = WiFi.channel();
    } else {
        info.ssid = "";
        info.ip = "0.0.0.0";
        info.mac = WiFi.macAddress();
        info.rssi = 0;
        info.channel = 0;
    }
    
    return info;
}

String NetworkTools::getEncryptionTypeStr(wifi_auth_mode_t encryptionType) {
    switch (encryptionType) {
        case WIFI_AUTH_OPEN: return "Open";
        case WIFI_AUTH_WEP: return "WEP";
        case WIFI_AUTH_WPA_PSK: return "WPA";
        case WIFI_AUTH_WPA2_PSK: return "WPA2";
        case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/WPA2";
        case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2-Enterprise";
        case WIFI_AUTH_WPA3_PSK: return "WPA3";
        default: return "Unknown";
    }
}

bool NetworkTools::isConnected() {
    return WiFi.isConnected();
}

void NetworkTools::onWiFiEvent(WiFiEvent_t event) {
    JsonDocument notification;
    
    switch (event) {
        case SYSTEM_EVENT_STA_CONNECTED:
            notification["event"] = "connected";
            notification["ssid"] = WiFi.SSID();
            mcpServer.broadcastNotification("network.event", notification);
            break;
            
        case SYSTEM_EVENT_STA_DISCONNECTED:
            notification["event"] = "disconnected";
            mcpServer.broadcastNotification("network.event", notification);
            break;
            
        case SYSTEM_EVENT_STA_GOT_IP:
            notification["event"] = "gotIP";
            notification["ip"] = WiFi.localIP().toString();
            mcpServer.broadcastNotification("network.event", notification);
            break;
            
        case SYSTEM_EVENT_AP_STACONNECTED:
            notification["event"] = "apClientConnected";
            notification["clients"] = WiFi.softAPgetStationNum();
            mcpServer.broadcastNotification("network.event", notification);
            break;
            
        case SYSTEM_EVENT_AP_STADISCONNECTED:
            notification["event"] = "apClientDisconnected";
            notification["clients"] = WiFi.softAPgetStationNum();
            mcpServer.broadcastNotification("network.event", notification);
            break;
    }
}