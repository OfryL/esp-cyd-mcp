#ifndef MCP_SERVER_H
#define MCP_SERVER_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WebSocketsServer.h>
#include <ESPAsyncWebServer.h>
#include <map>
#include <functional>
#include "config.h"

// MCP Message Types
enum MCPMessageType {
    MCP_REQUEST,
    MCP_RESPONSE,
    MCP_NOTIFICATION,
    MCP_ERROR
};

// MCP Tool Definition
struct MCPTool {
    String name;
    String description;
    JsonDocument parameters;
    std::function<JsonDocument(const JsonDocument&)> handler;
};

// MCP Server Class
class MCPServer {
private:
    AsyncWebServer* httpServer;
    WebSocketsServer* wsServer;
    std::map<String, MCPTool> tools;
    bool isRunning;
    
    // Message handling
    void handleWebSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length);
    void processMessage(uint8_t clientNum, const JsonDocument& message);
    void sendResponse(uint8_t clientNum, const String& id, const JsonDocument& result);
    void sendError(uint8_t clientNum, const String& id, int code, const String& message);
    void sendNotification(uint8_t clientNum, const String& method, const JsonDocument& params);
    
    // Tool registration helpers
    JsonDocument createToolSchema(const String& description, const JsonDocument& parameters);
    
public:
    MCPServer();
    ~MCPServer();
    
    // Server lifecycle
    void begin();
    void stop();
    void loop();
    
    // Tool registration
    void registerTool(const String& name, const String& description, 
                     const JsonDocument& parameters,
                     std::function<JsonDocument(const JsonDocument&)> handler);
    
    // Tool listing
    JsonDocument listTools();
    
    // Notification broadcasting
    void broadcastNotification(const String& method, const JsonDocument& params);
    
    // Client management
    size_t getClientCount() const;
    bool isClientConnected(uint8_t clientNum) const;
    
    // Server status
    bool isServerRunning() const { return isRunning; }
    String getServerInfo() const;
};

// Global MCP Server instance
extern MCPServer mcpServer;

#endif // MCP_SERVER_H