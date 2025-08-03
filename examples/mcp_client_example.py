#!/usr/bin/env python3
"""
ESP32 CYD MCP Client Example

This script demonstrates how to connect to the ESP32 CYD MCP server
and use various tools to control the board.

Requirements:
    pip install websocket-client
"""

import json
import time
import websocket
import threading

class MCPClient:
    def __init__(self, host, port=3001):
        self.url = f"ws://{host}:{port}"
        self.ws = None
        self.request_id = 0
        self.responses = {}
        self.connected = False
        
    def connect(self):
        """Connect to the MCP server"""
        self.ws = websocket.WebSocketApp(
            self.url,
            on_open=self._on_open,
            on_message=self._on_message,
            on_error=self._on_error,
            on_close=self._on_close
        )
        
        # Run WebSocket in a separate thread
        wst = threading.Thread(target=self.ws.run_forever)
        wst.daemon = True
        wst.start()
        
        # Wait for connection
        timeout = 5
        start = time.time()
        while not self.connected and time.time() - start < timeout:
            time.sleep(0.1)
            
        if not self.connected:
            raise Exception("Failed to connect to MCP server")
            
    def _on_open(self, ws):
        print(f"Connected to {self.url}")
        self.connected = True
        
    def _on_message(self, ws, message):
        try:
            data = json.loads(message)
            
            # Handle responses
            if "id" in data:
                self.responses[data["id"]] = data
                
            # Handle notifications
            elif "method" in data:
                print(f"Notification: {data['method']} - {data.get('params', {})}")
                
            # Handle welcome message
            elif data.get("type") == "welcome":
                print(f"Server: {data.get('name')} v{data.get('version')}")
                
        except json.JSONDecodeError:
            print(f"Invalid JSON: {message}")
            
    def _on_error(self, ws, error):
        print(f"WebSocket error: {error}")
        
    def _on_close(self, ws, close_status_code, close_msg):
        print("WebSocket closed")
        self.connected = False
        
    def invoke_tool(self, tool_name, arguments=None):
        """Invoke a tool on the MCP server"""
        self.request_id += 1
        request = {
            "jsonrpc": "2.0",
            "id": str(self.request_id),
            "method": "tools/invoke",
            "params": {
                "name": tool_name,
                "arguments": arguments or {}
            }
        }
        
        self.ws.send(json.dumps(request))
        
        # Wait for response
        timeout = 5
        start = time.time()
        while str(self.request_id) not in self.responses and time.time() - start < timeout:
            time.sleep(0.1)
            
        if str(self.request_id) in self.responses:
            response = self.responses.pop(str(self.request_id))
            if "error" in response:
                raise Exception(f"Tool error: {response['error']}")
            return response.get("result", {})
        else:
            raise Exception("Request timeout")
            
    def list_tools(self):
        """List available tools"""
        self.request_id += 1
        request = {
            "jsonrpc": "2.0",
            "id": str(self.request_id),
            "method": "tools/list",
            "params": {}
        }
        
        self.ws.send(json.dumps(request))
        
        # Wait for response
        timeout = 5
        start = time.time()
        while str(self.request_id) not in self.responses and time.time() - start < timeout:
            time.sleep(0.1)
            
        if str(self.request_id) in self.responses:
            response = self.responses.pop(str(self.request_id))
            return response.get("result", {}).get("tools", [])
        else:
            raise Exception("Request timeout")
            
    def close(self):
        """Close the connection"""
        if self.ws:
            self.ws.close()


def demo_display_tools(client):
    """Demonstrate display tools"""
    print("\n=== Display Tools Demo ===")
    
    # Clear screen
    print("Clearing screen...")
    client.invoke_tool("display.clear", {"color": "black"})
    time.sleep(0.5)
    
    # Draw text
    print("Drawing text...")
    client.invoke_tool("display.text", {
        "text": "MCP Demo",
        "x": 50,
        "y": 20,
        "color": "cyan",
        "size": 3
    })
    time.sleep(0.5)
    
    # Draw shapes
    print("Drawing shapes...")
    client.invoke_tool("display.rectangle", {
        "x": 20,
        "y": 60,
        "width": 200,
        "height": 100,
        "color": "white"
    })
    
    client.invoke_tool("display.fillCircle", {
        "x": 120,
        "y": 110,
        "radius": 30,
        "color": "red"
    })
    
    # Progress bar
    print("Drawing progress bar...")
    for i in range(0, 101, 10):
        client.invoke_tool("display.progressBar", {
            "x": 20,
            "y": 180,
            "width": 200,
            "height": 20,
            "value": i,
            "barColor": "green",
            "bgColor": "darkgray"
        })
        time.sleep(0.2)


def demo_audio_tools(client):
    """Demonstrate audio tools"""
    print("\n=== Audio Tools Demo ===")
    
    # Play notification sounds
    print("Playing notifications...")
    for notification_type in ["success", "error", "warning", "info"]:
        print(f"  {notification_type}")
        client.invoke_tool("audio.notification", {"type": notification_type})
        time.sleep(1)
    
    # Play beeps
    print("Playing beeps...")
    client.invoke_tool("audio.beep", {
        "count": 3,
        "frequency": 1000,
        "duration": 100,
        "pause": 100
    })
    time.sleep(1)
    
    # Play melody
    print("Playing melody...")
    client.invoke_tool("audio.playMelody", {
        "melody": "Mario",
        "repeat": False
    })


def demo_sensor_tools(client):
    """Demonstrate sensor tools"""
    print("\n=== Sensor Tools Demo ===")
    
    # Read all sensors
    print("Reading all sensors...")
    sensors = client.invoke_tool("sensor.readAll")
    
    print(f"Temperature: {sensors.get('temperature', {}).get('value', 'N/A')}°C")
    print(f"Light: {sensors.get('light', {}).get('value', 'N/A')} lux")
    print(f"Internal Temp: {sensors.get('internalTemp', {}).get('value', 'N/A')}°C")
    print(f"Hall Sensor: {sensors.get('hallSensor', {}).get('value', 'N/A')}")
    print(f"Battery: {sensors.get('battery', {}).get('voltage', 'N/A')}V")


def demo_system_tools(client):
    """Demonstrate system tools"""
    print("\n=== System Tools Demo ===")
    
    # Get system info
    print("Getting system info...")
    info = client.invoke_tool("system.info")
    
    print(f"Chip: {info.get('chip', {}).get('model', 'Unknown')}")
    print(f"Cores: {info.get('chip', {}).get('cores', 'Unknown')}")
    print(f"Free Memory: {info.get('memory', {}).get('free', 0) / 1024:.1f}KB")
    print(f"CPU Frequency: {info.get('cpu', {}).get('frequency', 0)}MHz")
    print(f"Uptime: {info.get('uptime', {}).get('formatted', 'Unknown')}")


def demo_network_tools(client):
    """Demonstrate network tools"""
    print("\n=== Network Tools Demo ===")
    
    # Get network status
    print("Getting network status...")
    status = client.invoke_tool("network.status")
    
    if status.get("connected"):
        print(f"Connected to: {status.get('ssid', 'Unknown')}")
        print(f"IP Address: {status.get('ip', 'Unknown')}")
        print(f"Signal: {status.get('rssi', 0)}dBm ({status.get('signalQuality', 0)}%)")
    else:
        print("Not connected to WiFi")


def demo_gpio_tools(client):
    """Demonstrate GPIO tools"""
    print("\n=== GPIO Tools Demo ===")
    
    # Configure a GPIO pin
    pin = 4  # Example pin
    print(f"Configuring GPIO {pin} as output...")
    client.invoke_tool("gpio.pinMode", {"pin": pin, "mode": "output"})
    
    # Blink LED
    print(f"Blinking GPIO {pin}...")
    for i in range(5):
        client.invoke_tool("gpio.digitalWrite", {"pin": pin, "value": True})
        time.sleep(0.5)
        client.invoke_tool("gpio.digitalWrite", {"pin": pin, "value": False})
        time.sleep(0.5)


def main():
    # ESP32 IP address (change this to your device's IP)
    ESP32_IP = "192.168.1.100"  # Change this!
    
    try:
        # Create client and connect
        print(f"Connecting to ESP32 CYD at {ESP32_IP}...")
        client = MCPClient(ESP32_IP)
        client.connect()
        
        # List available tools
        print("\nListing available tools...")
        tools = client.list_tools()
        print(f"Found {len(tools)} tools")
        
        # Run demos
        demo_display_tools(client)
        time.sleep(2)
        
        demo_audio_tools(client)
        time.sleep(2)
        
        demo_sensor_tools(client)
        time.sleep(2)
        
        demo_system_tools(client)
        time.sleep(2)
        
        demo_network_tools(client)
        time.sleep(2)
        
        # Uncomment to test GPIO (be careful with pin selection)
        # demo_gpio_tools(client)
        
        # Final message
        client.invoke_tool("display.clear", {"color": "black"})
        client.invoke_tool("display.text", {
            "text": "Demo Complete!",
            "x": 30,
            "y": 100,
            "color": "green",
            "size": 2,
            "center": True
        })
        
        print("\nDemo complete!")
        
    except Exception as e:
        print(f"Error: {e}")
        
    finally:
        if 'client' in locals():
            client.close()


if __name__ == "__main__":
    main()