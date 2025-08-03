#include "mcp_server.h"
#include <WiFi.h>

MCPServer mcpServer;

MCPServer::MCPServer() : isRunning(false) {
    httpServer = new AsyncWebServer(MCP_SERVER_PORT);
    wsServer = new WebSocketsServer(MCP_WEBSOCKET_PORT);
}

MCPServer::~MCPServer() {
    stop();
    delete httpServer;
    delete wsServer;
}

void MCPServer::begin() {
    if (isRunning) return;
    
    // Setup HTTP endpoints
    httpServer->on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
        JsonDocument doc;
        doc["name"] = MCP_SERVER_NAME;
        doc["version"] = MCP_VERSION;
        doc["protocol"] = "mcp";
        doc["endpoints"]["websocket"] = String("ws://") + WiFi.localIP().toString() + ":" + String(MCP_WEBSOCKET_PORT);
        doc["endpoints"]["tools"] = "/tools";
        
        String response;
        serializeJson(doc, response);
        request->send(200, "application/json", response);
    });
    
    httpServer->on("/tools", HTTP_GET, [this](AsyncWebServerRequest *request) {
        JsonDocument doc = listTools();
        String response;
        serializeJson(doc, response);
        request->send(200, "application/json", response);
    });
    
    // Start servers
    httpServer->begin();
    wsServer->begin();
    
    // Setup WebSocket event handler
    wsServer->onEvent([this](uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
        handleWebSocketEvent(num, type, payload, length);
    });
    
    isRunning = true;
    Serial.println("MCP Server started on port " + String(MCP_SERVER_PORT));
    Serial.println("WebSocket server on port " + String(MCP_WEBSOCKET_PORT));
}

void MCPServer::stop() {
    if (!isRunning) return;
    
    wsServer->close();
    httpServer->end();
    isRunning = false;
    
    Serial.println("MCP Server stopped");
}

void MCPServer::loop() {
    if (!isRunning) return;
    wsServer->loop();
}

void MCPServer::handleWebSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
    switch(type) {
        case WStype_DISCONNECTED:
            Serial.printf("Client %u disconnected\n", num);
            break;
            
        case WStype_CONNECTED: {
            IPAddress ip = wsServer->remoteIP(num);
            Serial.printf("Client %u connected from %s\n", num, ip.toString().c_str());
            
            // Send welcome message
            JsonDocument welcome;
            welcome["type"] = "welcome";
            welcome["version"] = MCP_VERSION;
            welcome["name"] = MCP_SERVER_NAME;
            welcome["capabilities"]["tools"] = true;
            welcome["capabilities"]["notifications"] = true;
            
            String welcomeStr;
            serializeJson(welcome, welcomeStr);
            wsServer->sendTXT(num, welcomeStr);
            break;
        }
        
        case WStype_TEXT: {
            // Parse JSON message
            JsonDocument doc;
            DeserializationError error = deserializeJson(doc, payload, length);
            
            if (error) {
                sendError(num, "", -32700, "Parse error: " + String(error.c_str()));
                return;
            }
            
            processMessage(num, doc);
            break;
        }
        
        case WStype_BIN:
            // Binary data not supported in MCP
            sendError(num, "", -32600, "Binary data not supported");
            break;
            
        case WStype_ERROR:
        case WStype_FRAGMENT_TEXT_START:
        case WStype_FRAGMENT_BIN_START:
        case WStype_FRAGMENT:
        case WStype_FRAGMENT_FIN:
            break;
    }
}

void MCPServer::processMessage(uint8_t clientNum, const JsonDocument& message) {
    String method = message["method"] | "";
    String id = message["id"] | "";
    JsonDocument params = message["params"];
    
    if (method.isEmpty()) {
        sendError(clientNum, id, -32600, "Invalid Request: missing method");
        return;
    }
    
    // Handle tool invocation
    if (method == "tools/invoke") {
        String toolName = params["name"] | "";
        
        if (toolName.isEmpty()) {
            sendError(clientNum, id, -32602, "Invalid params: missing tool name");
            return;
        }
        
        auto it = tools.find(toolName);
        if (it == tools.end()) {
            sendError(clientNum, id, -32601, "Tool not found: " + toolName);
            return;
        }
        
        try {
            JsonDocument result = it->second.handler(params["arguments"]);
            sendResponse(clientNum, id, result);
        } catch (const std::exception& e) {
            sendError(clientNum, id, -32603, "Tool execution error: " + String(e.what()));
        }
    }
    // Handle tool listing
    else if (method == "tools/list") {
        sendResponse(clientNum, id, listTools());
    }
    // Unknown method
    else {
        sendError(clientNum, id, -32601, "Method not found: " + method);
    }
}

void MCPServer::sendResponse(uint8_t clientNum, const String& id, const JsonDocument& result) {
    JsonDocument response;
    response["jsonrpc"] = "2.0";
    response["id"] = id;
    response["result"] = result;
    
    String responseStr;
    serializeJson(response, responseStr);
    wsServer->sendTXT(clientNum, responseStr);
}

void MCPServer::sendError(uint8_t clientNum, const String& id, int code, const String& message) {
    JsonDocument response;
    response["jsonrpc"] = "2.0";
    if (!id.isEmpty()) response["id"] = id;
    response["error"]["code"] = code;
    response["error"]["message"] = message;
    
    String responseStr;
    serializeJson(response, responseStr);
    wsServer->sendTXT(clientNum, responseStr);
}

void MCPServer::sendNotification(uint8_t clientNum, const String& method, const JsonDocument& params) {
    JsonDocument notification;
    notification["jsonrpc"] = "2.0";
    notification["method"] = method;
    notification["params"] = params;
    
    String notificationStr;
    serializeJson(notification, notificationStr);
    wsServer->sendTXT(clientNum, notificationStr);
}

void MCPServer::registerTool(const String& name, const String& description, 
                            const JsonDocument& parameters,
                            std::function<JsonDocument(const JsonDocument&)> handler) {
    MCPTool tool;
    tool.name = name;
    tool.description = description;
    tool.parameters = parameters;
    tool.handler = handler;
    
    tools[name] = tool;
    Serial.println("Registered MCP tool: " + name);
}

JsonDocument MCPServer::listTools() {
    JsonDocument doc;
    JsonArray toolArray = doc.createNestedArray("tools");
    
    for (const auto& pair : tools) {
        JsonObject toolObj = toolArray.createNestedObject();
        toolObj["name"] = pair.second.name;
        toolObj["description"] = pair.second.description;
        toolObj["inputSchema"] = pair.second.parameters;
    }
    
    return doc;
}

void MCPServer::broadcastNotification(const String& method, const JsonDocument& params) {
    for (uint8_t i = 0; i < MAX_CLIENTS; i++) {
        if (wsServer->clientIsConnected(i)) {
            sendNotification(i, method, params);
        }
    }
}

size_t MCPServer::getClientCount() const {
    size_t count = 0;
    for (uint8_t i = 0; i < MAX_CLIENTS; i++) {
        if (wsServer->clientIsConnected(i)) {
            count++;
        }
    }
    return count;
}

bool MCPServer::isClientConnected(uint8_t clientNum) const {
    return wsServer->clientIsConnected(clientNum);
}

String MCPServer::getServerInfo() const {
    return String("MCP Server v") + MCP_VERSION + " - " + 
           (isRunning ? "Running" : "Stopped") + 
           " - Clients: " + String(getClientCount());
}