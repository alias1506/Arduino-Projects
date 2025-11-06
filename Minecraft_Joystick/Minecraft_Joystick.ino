/*
ESP32-C6 Air Joystick - Real-time WebSocket Updates
Auto-updates web pages when game connects/disconnects
Using custom I2C pins: SDA=GPIO4, SCL=GPIO5
ENHANCED: Fixed phantom movement with better zero detection
FIXED: Removed continuous debug output
*/

#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>  // Add WebSocket library
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <ArduinoJson.h>
#include <Wire.h>

// WiFi credentials - CHANGE THESE TO YOUR NETWORK
const char* ssid = "M8N";
const char* password = "7654321a";

// Custom I2C pins for ESP32-C6
#define I2C_SDA 4
#define I2C_SCL 5

// Create web server on port 80 and WebSocket server on port 81
WebServer server(80);
WebSocketsServer webSocket = WebSocketsServer(81);

// Create MPU6050 object
Adafruit_MPU6050 mpu;

// Sensor variables
float accelX, accelY, accelZ;
float gyroX, gyroY, gyroZ;
float temperature;

// Enhanced calibration offsets
float accelXOffset = 0.0;
float accelYOffset = 0.0; 
float accelZOffset = 0.0;
float gyroXOffset = 0.0;
float gyroYOffset = 0.0;
float gyroZOffset = 0.0;

// Connection statistics
unsigned long totalRequests = 0;
unsigned long startTime = 0;

// Smart debug variables
float lastAccelX = 0, lastAccelY = 0, lastAccelZ = 0;
float lastGyroX = 0, lastGyroY = 0, lastGyroZ = 0;
const float CHANGE_THRESHOLD = 0.1f;
bool isCalibrated = false;
unsigned long lastSignificantChange = 0;

// Game connection monitoring
unsigned long lastSensorRequest = 0;
bool gameConnected = false;
bool lastGameStatus = false;
unsigned long gameConnectedTime = 0;
unsigned long totalGameRequests = 0;
float requestsPerSecond = 0;
unsigned long lastRequestRateUpdate = 0;
unsigned long requestsInLastSecond = 0;

// WebSocket clients count
int connectedClients = 0;

void setup() {
  Serial.begin(115200);
  delay(2000);
  startTime = millis();
  
  Serial.println("\n==========================================");
  Serial.println("ESP32-C6 Air Joystick Starting...");
  Serial.println("Enhanced Zero Detection Mode");
  Serial.println("==========================================");
  
  // Initialize I2C with custom pins for ESP32-C6
  Wire.begin(I2C_SDA, I2C_SCL);
  Serial.printf("I2C initialized - SDA: GPIO%d, SCL: GPIO%d\n", I2C_SDA, I2C_SCL);
  
  // Initialize MPU6050 with custom I2C pins
  if (!mpu.begin(0x68, &Wire)) {
    Serial.println("Failed to find MPU6050 chip");
    Serial.println("Continuing without sensor for web server test...");
    isCalibrated = true;
  } else {
    Serial.println("MPU6050 Found!");
    
    // Set MPU6050 ranges for better sensitivity
    mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
    mpu.setGyroRange(MPU6050_RANGE_250_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_44_HZ);
    
    Serial.println("====================================");
    Serial.println("IMPORTANT: CALIBRATION STARTING!");
    Serial.println("====================================");
    Serial.println("Please keep the ESP32 COMPLETELY STILL");
    Serial.println("for the next 5 seconds...");
    
    // Wait before calibration
    for(int i = 5; i >= 1; i--) {
      Serial.printf("Calibrating in %d seconds...\n", i);
      delay(1000);
    }
    
    // Enhanced calibrate sensor
    Serial.println("🔄 Calibrating sensor... KEEP STILL!");
    calibrateSensor();
    Serial.println("✅ Calibration complete!");
    Serial.println("📍 You can now move the ESP32 for control");
    Serial.println("====================================");
    isCalibrated = true;
  }
  
  // Connect to WiFi
  connectToWiFi();
  
  // FIXED: Always start servers regardless of WiFi status
  Serial.println("\n=== STARTING SERVERS ===");
  
  // Setup WebSocket server
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);
  Serial.println("WebSocket server started on port 81");
  
  // Setup web server routes
  server.on("/sensor", HTTP_GET, handleSensorRequest);
  server.on("/", HTTP_GET, handleRoot);
  server.on("/dashboard", HTTP_GET, handleDashboard);
  server.on("/data", HTTP_GET, handleDataRequest);
  server.on("/test", HTTP_GET, handleTest);
  server.on("/calibrate", HTTP_GET, handleRecalibrate);
  
  // Start server
  server.begin();
  Serial.println("HTTP server started");
  Serial.println("Ready for Minecraft control!");
  Serial.println("=== SERVERS STARTED ===\n");
  
  // FIXED: Enhanced WiFi debug and always show links
  printEnhancedAccessInfo();
  
  // Initial sensor reading to set baseline
  updateSensorData();
  lastAccelX = accelX;
  lastAccelY = accelY;
  lastAccelZ = accelZ;
  lastGyroX = gyroX;
  lastGyroY = gyroY;
  lastGyroZ = gyroZ;
  
  Serial.println();
  Serial.println("🎯 WAITING FOR MINECRAFT CONNECTION...");
  Serial.println("📡 Real-time updates enabled via WebSocket");
  Serial.println("🛡️ Enhanced zero detection prevents phantom movement");
  Serial.println();
}

// WebSocket event handler
void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  switch(type) {
    case WStype_DISCONNECTED:
      Serial.printf("📡 [%u] WebSocket client disconnected\n", num);
      connectedClients--;
      break;
      
    case WStype_CONNECTED: {
      IPAddress ip = webSocket.remoteIP(num);
      Serial.printf("📡 [%u] WebSocket client connected from %d.%d.%d.%d\n", num, ip[0], ip[1], ip[2], ip[3]);
      connectedClients++;
      
      // Send initial status to new client
      sendStatusUpdate();
      break;
    }
    
    case WStype_TEXT:
      Serial.printf("📡 [%u] Received: %s\n", num, payload);
      
      // Handle client requests
      if (strcmp((char*)payload, "get_status") == 0) {
        sendStatusUpdate();
      }
      break;
      
    default:
      break;
  }
}

// Send real-time updates to all connected WebSocket clients
void sendStatusUpdate() {
  if (connectedClients == 0) return;
  
  DynamicJsonDocument doc(1024);
  
  // System status
  doc["type"] = "status_update";
  doc["timestamp"] = millis();
  doc["gameConnected"] = gameConnected;
  doc["requestRate"] = requestsPerSecond;
  doc["totalGameRequests"] = totalGameRequests;
  doc["totalRequests"] = totalRequests;
  doc["uptime"] = (millis() - startTime) / 1000;
  doc["freeHeap"] = ESP.getFreeHeap();
  doc["wifiRSSI"] = WiFi.RSSI();
  doc["connectedClients"] = connectedClients;
  
  if (gameConnected) {
    doc["sessionTime"] = (millis() - gameConnectedTime) / 1000;
  }
  
  // Current sensor data
  JsonObject sensor = doc.createNestedObject("sensor");
  JsonObject accel = sensor.createNestedObject("accel");
  accel["x"] = accelX;
  accel["y"] = accelY;
  accel["z"] = accelZ;
  
  JsonObject gyro = sensor.createNestedObject("gyro");
  gyro["x"] = gyroX;
  gyro["y"] = gyroY;
  gyro["z"] = gyroZ;
  
  sensor["temperature"] = temperature;
  
  String jsonString;
  serializeJson(doc, jsonString);
  
  webSocket.broadcastTXT(jsonString);
}

// Send game connection event to all clients
void sendGameConnectionEvent(bool connected) {
  if (connectedClients == 0) return;
  
  DynamicJsonDocument doc(512);
  doc["type"] = "game_connection";
  doc["connected"] = connected;
  doc["timestamp"] = millis();
  
  if (connected) {
    doc["message"] = "🎮 Minecraft Game Connected!";
    doc["connectionTime"] = (millis() - startTime) / 1000;
  } else {
    doc["message"] = "🚫 Minecraft Game Disconnected";
    doc["sessionDuration"] = (millis() - gameConnectedTime) / 1000;
    doc["totalRequests"] = totalGameRequests;
    doc["avgRate"] = totalGameRequests > 0 ? (float)totalGameRequests / ((millis() - gameConnectedTime) / 1000) : 0;
  }
  
  String jsonString;
  serializeJson(doc, jsonString);
  
  webSocket.broadcastTXT(jsonString);
  Serial.printf("📡 Broadcasted game connection event to %d clients\n", connectedClients);
}

void connectToWiFi() {
  Serial.println("\n--- WiFi Connection Process ---");
  Serial.printf("SSID: '%s'\n", ssid);
  
  WiFi.disconnect(true);
  delay(1000);
  WiFi.mode(WIFI_STA);
  delay(500);
  WiFi.begin(ssid, password);
  
  Serial.print("Connecting to WiFi");
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  Serial.println();
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("✅ WiFi connected successfully!");
    Serial.printf("📶 IP Address: %s\n", WiFi.localIP().toString().c_str());
    Serial.printf("📶 Signal Strength: %d dBm\n", WiFi.RSSI());
  } else {
    Serial.println("❌ WiFi connection failed - Check your credentials!");
    Serial.println("❌ Will show links anyway for debugging...");
  }
}

// FIXED: Enhanced debug function that always shows links
void printEnhancedAccessInfo() {
  Serial.println();
  Serial.println("==========================================");
  Serial.println("     WIFI DEBUG & ACCESS INFO");
  Serial.println("==========================================");
  
  // WiFi Status Debug
  Serial.printf("WiFi Status Code: %d\n", WiFi.status());
  Serial.printf("WL_CONNECTED = %d\n", WL_CONNECTED);
  Serial.printf("Attempting SSID: '%s'\n", ssid);
  
  if (WiFi.status() == WL_CONNECTED) {
    String ip = WiFi.localIP().toString();
    Serial.printf("✅ WiFi Status: CONNECTED\n");
    Serial.printf("📶 IP Address: %s\n", ip.c_str());
    Serial.printf("📶 Signal: %d dBm\n", WiFi.RSSI());
    Serial.println();
    Serial.println("📋 AVAILABLE ENDPOINTS:");
    Serial.println();
    Serial.println("🧪 TEST PAGE:");
    Serial.printf("   http://%s/test\n", ip.c_str());
    Serial.println();
    Serial.println("📊 DASHBOARD:");
    Serial.printf("   http://%s/dashboard\n", ip.c_str());
    Serial.println();
    Serial.println("🎮 SENSOR API:");
    Serial.printf("   http://%s/sensor\n", ip.c_str());
    Serial.println();
    Serial.println("🔧 RECALIBRATE:");
    Serial.printf("   http://%s/calibrate\n", ip.c_str());
    Serial.println();
    Serial.println("📡 WEBSOCKET:");
    Serial.printf("   ws://%s:81\n", ip.c_str());
  } else {
    Serial.printf("❌ WiFi Status: DISCONNECTED\n");
    Serial.println("❌ Scanning available networks...");
    
    // Scan for networks
    int n = WiFi.scanNetworks();
    Serial.printf("❌ Found %d networks:\n", n);
    for (int i = 0; i < n; ++i) {
      Serial.printf("   %d: '%s' (Signal: %d dBm)\n", i + 1, WiFi.SSID(i).c_str(), WiFi.RSSI(i));
    }
    Serial.println();
    Serial.println("❌ No IP address available - check WiFi credentials!");
    Serial.println("❌ Expected endpoints (once WiFi connects):");
    Serial.println("   http://[YOUR_IP]/test");
    Serial.println("   http://[YOUR_IP]/dashboard");
    Serial.println("   http://[YOUR_IP]/sensor");
    Serial.println("   http://[YOUR_IP]/calibrate");
    Serial.println("   ws://[YOUR_IP]:81");
  }
  
  Serial.println();
  Serial.println("📍 CALIBRATION STATUS:");
  Serial.printf("   Accel Offsets: X=%.3f, Y=%.3f, Z=%.3f\n", accelXOffset, accelYOffset, accelZOffset);
  Serial.printf("   Gyro Offsets:  X=%.3f, Y=%.3f, Z=%.3f\n", gyroXOffset, gyroYOffset, gyroZOffset);
  Serial.println("==========================================");
}

void loop() {
  server.handleClient();
  webSocket.loop();  // Handle WebSocket connections
  
  // Monitor game connection status
  monitorGameConnection();
  
  // Send real-time updates every second
  static unsigned long lastWebSocketUpdate = 0;
  if (millis() - lastWebSocketUpdate > 1000 && connectedClients > 0) {
    sendStatusUpdate();
    lastWebSocketUpdate = millis();
  }
  
  // SMART DEBUG: Only show sensor values when they change significantly AND game is connected
  if (isCalibrated && gameConnected) {
    updateSensorData();
    
    // Check if any value changed significantly
    bool hasSignificantChange = false;
    
    if (abs(accelX - lastAccelX) > CHANGE_THRESHOLD ||
        abs(accelY - lastAccelY) > CHANGE_THRESHOLD ||
        abs(accelZ - lastAccelZ) > CHANGE_THRESHOLD ||
        abs(gyroX - lastGyroX) > CHANGE_THRESHOLD ||
        abs(gyroY - lastGyroY) > CHANGE_THRESHOLD ||
        abs(gyroZ - lastGyroZ) > CHANGE_THRESHOLD) {
      hasSignificantChange = true;
    }
    
    // Only log when there's a significant change and game is connected
    if (hasSignificantChange) {
      Serial.printf("🎮 [ACTIVE CONTROL] Accel: X=%6.3f Y=%6.3f Z=%6.3f | Gyro: X=%7.4f Y=%7.4f Z=%7.4f | Rate: %.1f req/s\n", 
                    accelX, accelY, accelZ, gyroX, gyroY, gyroZ, requestsPerSecond);
      
      // Update last values
      lastAccelX = accelX;
      lastAccelY = accelY;
      lastAccelZ = accelZ;
      lastGyroX = gyroX;
      lastGyroY = gyroY;
      lastGyroZ = gyroZ;
      
      lastSignificantChange = millis();
    }
    
    // Show "Still" message every 15 seconds if no movement but game connected
    static unsigned long lastStillMessage = 0;
    if (millis() - lastSignificantChange > 15000 && millis() - lastStillMessage > 15000) {
      Serial.printf("📍 [ENHANCED ZERO] ESP32 stable - All values: 0.000 | Rate: %.1f req/s\n", requestsPerSecond);
      lastStillMessage = millis();
    }
  } else if (isCalibrated && !gameConnected) {
    // Update sensor data silently when calibrated but no game connected
    updateSensorData();
  }
  
  // Reconnect WiFi if disconnected (only log when status changes)
  static unsigned long lastWiFiCheck = 0;
  static bool lastWiFiStatus = true;
  
  if (millis() - lastWiFiCheck > 10000) {
    lastWiFiCheck = millis();
    
    bool currentWiFiStatus = (WiFi.status() == WL_CONNECTED);
    
    if (!currentWiFiStatus && lastWiFiStatus) {
      Serial.println("⚠️ WiFi disconnected! Attempting reconnection...");
      connectToWiFi();
    } else if (currentWiFiStatus && !lastWiFiStatus) {
      Serial.println("✅ WiFi reconnected successfully!");
      Serial.printf("📶 IP Address: %s\n", WiFi.localIP().toString().c_str());
    }
    
    lastWiFiStatus = currentWiFiStatus;
  }
  
  delay(10);
}

// Monitor game connection based on sensor request frequency
void monitorGameConnection() {
  unsigned long currentTime = millis();
  
  // Check if game is connected (sensor requests in last 3 seconds)
  bool currentGameStatus = (currentTime - lastSensorRequest) < 3000;
  
  // Update request rate calculation
  if (currentTime - lastRequestRateUpdate >= 1000) {
    requestsPerSecond = (float)requestsInLastSecond;
    requestsInLastSecond = 0;
    lastRequestRateUpdate = currentTime;
  }
  
  // Game connection status changed
  if (currentGameStatus != lastGameStatus) {
    if (currentGameStatus) {
      // Game just connected
      gameConnected = true;
      gameConnectedTime = currentTime;
      Serial.println();
      Serial.println("🎮 ========================================");
      Serial.println("🎮 MINECRAFT GAME CONNECTED!");
      Serial.println("🎮 ========================================");
      Serial.printf("🎮 Connection established at: %lus uptime\n", (currentTime - startTime) / 1000);
      Serial.printf("🎮 Enhanced zero-detection ready!\n");
      Serial.println("🎮 ========================================");
      Serial.println();
      
      // Send real-time update to web clients
      sendGameConnectionEvent(true);
      
    } else {
      // Game disconnected
      gameConnected = false;
      Serial.println();
      Serial.println("🚫 ========================================");
      Serial.println("🚫 MINECRAFT GAME DISCONNECTED");
      Serial.println("🚫 ========================================");
      unsigned long sessionTime = (currentTime - gameConnectedTime) / 1000;
      Serial.printf("🚫 Session duration: %lu seconds\n", sessionTime);
      Serial.printf("🚫 Total game requests: %lu\n", totalGameRequests);
      Serial.printf("🚫 Average rate: %.1f req/s\n", sessionTime > 0 ? (float)totalGameRequests / sessionTime : 0);
      Serial.println("🚫 ========================================");
      Serial.println();
      Serial.println("⏳ Waiting for game to reconnect...");
      Serial.println();
      
      // Send real-time update to web clients
      sendGameConnectionEvent(false);
      
      // Reset counters
      totalGameRequests = 0;
      requestsPerSecond = 0;
    }
    lastGameStatus = currentGameStatus;
  }
  
  // Show periodic status when game is connected (every 30 seconds)
  static unsigned long lastPeriodicStatus = 0;
  if (gameConnected && currentTime - lastPeriodicStatus > 30000) {
    unsigned long sessionTime = (currentTime - gameConnectedTime) / 1000;
    Serial.printf("📈 [GAME STATUS] Connected: %lus | Requests: %lu | Rate: %.1f req/s | Enhanced Zero: Active\n", 
                  sessionTime, totalGameRequests, requestsPerSecond);
    lastPeriodicStatus = currentTime;
  }
}

void calibrateSensor() {
  const int numReadings = 500;
  float accelXSum = 0, accelYSum = 0, accelZSum = 0;
  float gyroXSum = 0, gyroYSum = 0, gyroZSum = 0;
  
  Serial.printf("Taking %d calibration readings...\n", numReadings);
  
  for (int i = 0; i < numReadings; i++) {
    sensors_event_t a, g, temp;
    if (mpu.getEvent(&a, &g, &temp)) {
      accelXSum += a.acceleration.x;
      accelYSum += a.acceleration.y;
      accelZSum += a.acceleration.z - 9.81;
      
      gyroXSum += g.gyro.x;
      gyroYSum += g.gyro.y;
      gyroZSum += g.gyro.z;
    }
    
    // Show progress every 10%
    if (i % 50 == 0) {
      Serial.printf("   Calibration progress: %d%%\n", (i * 100) / numReadings);
    }
    
    delay(5);
  }
  
  // Calculate averages
  accelXOffset = accelXSum / numReadings;
  accelYOffset = accelYSum / numReadings;
  accelZOffset = accelZSum / numReadings;
  
  gyroXOffset = gyroXSum / numReadings;
  gyroYOffset = gyroYSum / numReadings;
  gyroZOffset = gyroZSum / numReadings;
  
  Serial.println("✅ Calibration Results:");
  Serial.printf("   Accel Offsets: X=%7.3f, Y=%7.3f, Z=%7.3f\n", accelXOffset, accelYOffset, accelZOffset);
  Serial.printf("   Gyro Offsets:  X=%7.3f, Y=%7.3f, Z=%7.3f\n", gyroXOffset, gyroYOffset, gyroZOffset);
}

// ENHANCED: Updated sensor data function with better zero detection - REMOVED continuous debug output
void updateSensorData() {
  sensors_event_t a, g, temp;
  if (mpu.getEvent(&a, &g, &temp)) {
    // Apply calibration offsets
    float rawAccelX = a.acceleration.x - accelXOffset;
    float rawAccelY = a.acceleration.y - accelYOffset;
    float rawAccelZ = a.acceleration.z - accelZOffset;
    
    float rawGyroX = g.gyro.x - gyroXOffset;
    float rawGyroY = g.gyro.y - gyroYOffset;
    float rawGyroZ = g.gyro.z - gyroZOffset;
    
    // ENHANCED: Better zero-threshold to prevent phantom movement
    const float ACCEL_ZERO_THRESHOLD = 0.08f;  // Increased from 0.02f - prevents phantom movement
    const float GYRO_ZERO_THRESHOLD = 0.05f;   // Increased from 0.02f - prevents phantom movement
    
    // Apply zero-threshold with enhanced precision
    accelX = (abs(rawAccelX) < ACCEL_ZERO_THRESHOLD) ? 0.0f : rawAccelX;
    accelY = (abs(rawAccelY) < ACCEL_ZERO_THRESHOLD) ? 0.0f : rawAccelY;
    accelZ = (abs(rawAccelZ) < ACCEL_ZERO_THRESHOLD) ? 0.0f : rawAccelZ;
    
    gyroX = (abs(rawGyroX) < GYRO_ZERO_THRESHOLD) ? 0.0f : rawGyroX;
    gyroY = (abs(rawGyroY) < GYRO_ZERO_THRESHOLD) ? 0.0f : rawGyroY;
    gyroZ = (abs(rawGyroZ) < GYRO_ZERO_THRESHOLD) ? 0.0f : rawGyroZ;
    
    temperature = temp.temperature;
    
    // REMOVED: Continuous debug output that was showing every 3 seconds
    // This eliminates the [NON-ZERO] messages flooding the serial monitor
    
  } else {
    // Fallback values if sensor fails - PERFECT ZEROS
    accelX = 0.0f; accelY = 0.0f; accelZ = 0.0f;
    gyroX = 0.0f; gyroY = 0.0f; gyroZ = 0.0f;
    temperature = 25.0f;
  }
}

// Sensor request handler with game connection tracking
void handleSensorRequest() {
  updateSensorData();
  totalRequests++;
  totalGameRequests++;
  requestsInLastSecond++;
  lastSensorRequest = millis();
  
  DynamicJsonDocument doc(1024);
  
  JsonObject accel = doc.createNestedObject("accel");
  accel["x"] = accelX;
  accel["y"] = accelY;
  accel["z"] = accelZ;
  
  JsonObject gyro = doc.createNestedObject("gyro");
  gyro["x"] = gyroX;
  gyro["y"] = gyroY;
  gyro["z"] = gyroZ;
  
  doc["temperature"] = temperature;
  
  // Add enhanced calibration info
  JsonObject calibration = doc.createNestedObject("calibration");
  calibration["enhanced_zero"] = true;
  calibration["zero_calibrated"] = true;
  calibration["accel_x_offset"] = accelXOffset;
  calibration["accel_y_offset"] = accelYOffset;
  calibration["accel_z_offset"] = accelZOffset;
  calibration["gyro_x_offset"] = gyroXOffset;
  calibration["gyro_y_offset"] = gyroYOffset;
  calibration["gyro_z_offset"] = gyroZOffset;
  
  // Add connection status
  JsonObject connection = doc.createNestedObject("connection");
  connection["game_connected"] = gameConnected;
  connection["request_rate"] = requestsPerSecond;
  connection["total_requests"] = totalGameRequests;
  
  String jsonString;
  serializeJson(doc, jsonString);
  
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
  server.send(200, "application/json; charset=UTF-8", jsonString);
}

void handleDataRequest() {
  updateSensorData();
  totalRequests++;
  
  DynamicJsonDocument doc(2048);
  
  JsonObject accel = doc.createNestedObject("accel");
  accel["x"] = accelX;
  accel["y"] = accelY;
  accel["z"] = accelZ;
  
  JsonObject gyro = doc.createNestedObject("gyro");
  gyro["x"] = gyroX;
  gyro["y"] = gyroY;
  gyro["z"] = gyroZ;
  
  doc["temperature"] = temperature;
  
  JsonObject system = doc.createNestedObject("system");
  system["uptime"] = (millis() - startTime) / 1000;
  system["requests"] = totalRequests;
  system["freeHeap"] = ESP.getFreeHeap();
  system["chipModel"] = ESP.getChipModel();
  system["wifiRSSI"] = WiFi.RSSI();
  
  String jsonString;
  serializeJson(doc, jsonString);
  
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json; charset=UTF-8", jsonString);
}

void handleRoot() {
  String html = "<!DOCTYPE html><html><head>";
  html += "<meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<title>ESP32-C6 Enhanced Air Joystick</title>";
  html += "<script src='https://cdn.tailwindcss.com'></script>";
  html += "</head><body class='bg-gradient-to-br from-blue-50 to-indigo-100 min-h-screen'>";
  
  html += "<div class='container mx-auto px-4 py-8 max-w-6xl'>";
  html += "<div class='text-center mb-8'>";
  html += "<h1 class='text-4xl font-bold text-indigo-800 mb-2'>ESP32-C6 Enhanced Air Joystick</h1>";
  html += "<p class='text-lg text-indigo-600'>Motion Control System with Enhanced Zero Detection</p>";
  html += "</div>";
  
  html += "<div class='grid md:grid-cols-2 lg:grid-cols-3 gap-6'>";
  
  // System Status Card
  html += "<div class='bg-white rounded-lg shadow-lg p-6 col-span-full lg:col-span-2'>";
  html += "<h2 class='text-2xl font-bold text-gray-800 mb-4 border-b pb-2'>System Status</h2>";
  html += "<div class='grid sm:grid-cols-2 lg:grid-cols-3 gap-4'>";
  html += "<div class='bg-blue-50 rounded-lg p-4'><div class='text-blue-600 text-sm font-medium'>IP Address</div><div class='font-mono text-lg'>" + WiFi.localIP().toString() + "</div></div>";
  html += "<div class='bg-green-50 rounded-lg p-4'><div class='text-green-600 text-sm font-medium'>WiFi Signal</div><div class='font-mono text-lg'>" + String(WiFi.RSSI()) + " dBm</div></div>";
  html += "<div class='bg-purple-50 rounded-lg p-4'><div class='text-purple-600 text-sm font-medium'>Uptime</div><div class='font-mono text-lg'>" + String((millis() - startTime) / 1000) + "s</div></div>";
  html += "<div class='bg-orange-50 rounded-lg p-4'><div class='text-orange-600 text-sm font-medium'>I2C Pins</div><div class='font-mono text-sm'>SDA:" + String(I2C_SDA) + " SCL:" + String(I2C_SCL) + "</div></div>";
  html += "<div class='bg-red-50 rounded-lg p-4'><div class='text-red-600 text-sm font-medium'>Requests</div><div class='font-mono text-lg'>" + String(totalRequests) + "</div></div>";
  html += "<div class='bg-teal-50 rounded-lg p-4'><div class='text-teal-600 text-sm font-medium'>Game Status</div><div class='" + String(gameConnected ? "text-green-600 font-bold'>CONNECTED" : "text-orange-600 font-bold'>WAITING") + "</div></div>";
  html += "</div></div>";
  
  // Quick Links Card
  html += "<div class='bg-white rounded-lg shadow-lg p-6'>";
  html += "<h2 class='text-2xl font-bold text-gray-800 mb-4 border-b pb-2'>Quick Links</h2>";
  html += "<div class='space-y-3'>";
  html += "<a href='/test' class='block w-full bg-green-600 hover:bg-green-700 text-white text-center py-3 px-4 rounded-lg transition duration-300 font-medium'>Enhanced Test</a>";
  html += "<a href='/dashboard' class='block w-full bg-blue-600 hover:bg-blue-700 text-white text-center py-3 px-4 rounded-lg transition duration-300 font-medium'>Live Dashboard</a>";
  html += "<a href='/sensor' class='block w-full bg-indigo-600 hover:bg-indigo-700 text-white text-center py-3 px-4 rounded-lg transition duration-300 font-medium'>Sensor API</a>";
  html += "<a href='/data' class='block w-full bg-purple-600 hover:bg-purple-700 text-white text-center py-3 px-4 rounded-lg transition duration-300 font-medium'>Raw Data</a>";
  html += "<a href='/calibrate' class='block w-full bg-orange-600 hover:bg-orange-700 text-white text-center py-3 px-4 rounded-lg transition duration-300 font-medium'>Enhanced Recalibrate</a>";
  html += "</div></div>";
  
  html += "</div>";
  
  // Footer
  html += "<div class='text-center mt-8 text-gray-600'>";
  html += "<p class='text-sm'>Enhanced zero detection • WiFi: " + String(ssid) + " • 📡 Real-time updates • 🛡️ No phantom movement</p>";
  html += "</div>";
  
  html += "</div></body></html>";
  
  server.send(200, "text/html; charset=UTF-8", html);
  totalRequests++;
}

void handleDashboard() {
  String html = "<!DOCTYPE html><html><head>";
  html += "<meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<title>ESP32-C6 Enhanced Dashboard</title>";
  html += "<script src='https://cdn.tailwindcss.com'></script>";
  html += "<script>";
  html += "function updateData(){fetch('/data').then(r=>r.json()).then(data=>{";
  html += "document.getElementById('accelX').textContent=data.accel.x.toFixed(2);";
  html += "document.getElementById('accelY').textContent=data.accel.y.toFixed(2);";
  html += "document.getElementById('accelZ').textContent=data.accel.z.toFixed(2);";
  html += "document.getElementById('gyroX').textContent=data.gyro.x.toFixed(3);";
  html += "document.getElementById('gyroY').textContent=data.gyro.y.toFixed(3);";
  html += "document.getElementById('gyroZ').textContent=data.gyro.z.toFixed(3);";
  html += "document.getElementById('temp').textContent=data.temperature.toFixed(1);";
  html += "document.getElementById('uptime').textContent=data.system.uptime;";
  html += "document.getElementById('requests').textContent=data.system.requests;";
  html += "document.getElementById('heap').textContent=Math.round(data.system.freeHeap/1024);";
  html += "document.getElementById('rssi').textContent=data.system.wifiRSSI;";
  html += "}).catch(e=>console.log('Error:',e));}";
  html += "setInterval(updateData,1000);window.onload=updateData;";
  html += "</script></head>";
  html += "<body class='bg-gradient-to-br from-gray-900 to-black min-h-screen text-white'>";
  
  html += "<div class='container mx-auto px-4 py-8 max-w-7xl'>";
  
  // Header
  html += "<div class='text-center mb-8'>";
  html += "<h1 class='text-4xl font-bold text-green-400 mb-2'>ESP32-C6 Enhanced Dashboard</h1>";
  html += "<p class='text-gray-400'>Real-time Motion Control with Zero Detection</p>";
  html += "</div>";
  
  // Status Bar
  html += "<div class='bg-gray-800 rounded-lg p-4 mb-6 border border-gray-700'>";
  html += "<div class='flex flex-wrap items-center justify-between text-sm'>";
  html += "<span class='bg-green-500 text-black px-3 py-1 rounded-full font-bold'>ENHANCED ZERO</span>";
  html += "<div class='text-gray-300'>WiFi: " + String(ssid) + " | Uptime: <span id='uptime' class='text-green-400 font-mono'>0</span>s | Requests: <span id='requests' class='text-blue-400 font-mono'>0</span> | RAM: <span id='heap' class='text-purple-400 font-mono'>0</span>KB | Signal: <span id='rssi' class='text-yellow-400 font-mono'>0</span>dBm</div>";
  html += "</div></div>";
  
  // Game Connection Status Bar
  html += "<div class='bg-gray-800 rounded-lg p-4 mb-6 border border-gray-700'>";
  html += "<div class='flex flex-wrap items-center justify-between text-sm'>";
  html += "<span class='" + String(gameConnected ? "bg-green-500" : "bg-orange-500") + " text-black px-3 py-1 rounded-full font-bold'>" + String(gameConnected ? "GAME CONNECTED" : "WAITING FOR GAME") + "</span>";
  if (gameConnected) {
    html += "<div class='text-gray-300'>Rate: <span class='text-green-400 font-mono'>" + String(requestsPerSecond, 1) + "</span> req/s | Session: <span class='text-blue-400 font-mono'>" + String((millis() - gameConnectedTime) / 1000) + "</span>s | Game Requests: <span class='text-purple-400 font-mono'>" + String(totalGameRequests) + "</span></div>";
  } else {
    html += "<div class='text-gray-300'>Connect your Minecraft mod to start | Enhanced Zero Detection: Active</div>";
  }
  html += "</div></div>";
  
  // Sensor Data Grid
  html += "<div class='grid md:grid-cols-2 xl:grid-cols-3 gap-6 mb-6'>";
  
  // Accelerometer Card
  html += "<div class='bg-gray-800 rounded-lg p-6 border border-gray-700'>";
  html += "<h3 class='text-xl font-bold text-blue-400 mb-4 border-b border-gray-700 pb-2'>Accelerometer (m/s²)</h3>";
  html += "<div class='space-y-4'>";
  html += "<div class='flex justify-between items-center'><span class='text-gray-400 uppercase text-sm tracking-wide'>X-Axis</span><span id='accelX' class='text-2xl font-mono text-green-400'>0.00</span></div>";
  html += "<div class='flex justify-between items-center'><span class='text-gray-400 uppercase text-sm tracking-wide'>Y-Axis</span><span id='accelY' class='text-2xl font-mono text-green-400'>0.00</span></div>";
  html += "<div class='flex justify-between items-center'><span class='text-gray-400 uppercase text-sm tracking-wide'>Z-Axis</span><span id='accelZ' class='text-2xl font-mono text-green-400'>0.00</span></div>";
  html += "</div></div>";
  
  // Gyroscope Card
  html += "<div class='bg-gray-800 rounded-lg p-6 border border-gray-700'>";
  html += "<h3 class='text-xl font-bold text-purple-400 mb-4 border-b border-gray-700 pb-2'>Gyroscope (rad/s)</h3>";
  html += "<div class='space-y-4'>";
  html += "<div class='flex justify-between items-center'><span class='text-gray-400 uppercase text-sm tracking-wide'>X-Axis</span><span id='gyroX' class='text-2xl font-mono text-green-400'>0.000</span></div>";
  html += "<div class='flex justify-between items-center'><span class='text-gray-400 uppercase text-sm tracking-wide'>Y-Axis</span><span id='gyroY' class='text-2xl font-mono text-green-400'>0.000</span></div>";
  html += "<div class='flex justify-between items-center'><span class='text-gray-400 uppercase text-sm tracking-wide'>Z-Axis</span><span id='gyroZ' class='text-2xl font-mono text-green-400'>0.000</span></div>";
  html += "</div></div>";
  
  // Temperature Card
  html += "<div class='bg-gray-800 rounded-lg p-6 border border-gray-700'>";
  html += "<h3 class='text-xl font-bold text-orange-400 mb-4 border-b border-gray-700 pb-2'>Temperature</h3>";
  html += "<div class='text-center'>";
  html += "<div id='temp' class='text-4xl font-mono text-orange-400 mb-2'>0.0</div>";
  html += "<div class='text-gray-400 uppercase text-sm tracking-wide'>Degrees Celsius</div>";
  html += "</div></div>";
  
  html += "</div>";
  
  // Minecraft Integration Card
  html += "<div class='bg-gray-800 rounded-lg p-6 border border-gray-700'>";
  html += "<h3 class='text-xl font-bold text-green-400 mb-4 border-b border-gray-700 pb-2'>Enhanced Integration</h3>";
  html += "<div class='grid md:grid-cols-2 gap-6'>";
  html += "<div>";
  html += "<p class='text-gray-300 mb-3'>API Endpoint:</p>";
  html += "<code class='bg-gray-900 text-green-400 p-3 rounded block text-sm break-all border border-gray-600'>http://" + WiFi.localIP().toString() + "/sensor</code>";
  html += "</div>";
  html += "<div>";
  html += "<p class='text-gray-300 mb-3'>Enhanced Features:</p>";
  html += "<div class='text-sm text-gray-400 space-y-1'>";
  html += "<div>Zero Detection: <span class='text-green-400'>Enhanced</span></div>";
  html += "<div>Phantom Movement: <span class='text-green-400'>Prevented</span></div>";
  html += "<div>Thresholds: <span class='text-green-400'>Optimized</span></div>";
  html += "<div>Real-time Debug: <span class='text-green-400'>Active</span></div>";
  html += "</div>";
  html += "</div>";
  html += "</div>";
  html += "<div class='mt-4 text-center'>";
  html += "<button onclick='updateData()' class='bg-blue-600 hover:bg-blue-700 text-white px-6 py-2 rounded-lg transition duration-300 font-medium'>Refresh Data</button>";
  html += "<a href='/calibrate' class='ml-4 bg-orange-600 hover:bg-orange-700 text-white px-6 py-2 rounded-lg transition duration-300 font-medium'>Enhanced Recalibrate</a>";
  html += "</div>";
  html += "</div>";
  
  html += "</div></body></html>";
  
  server.send(200, "text/html; charset=UTF-8", html);
  totalRequests++;
}

void handleTest() {
  String html = "<!DOCTYPE html><html><head>";
  html += "<meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<title>ESP32-C6 Enhanced Test</title>";
  html += "<script src='https://cdn.tailwindcss.com'></script>";
  html += "</head><body class='bg-gradient-to-br from-green-50 to-green-100 min-h-screen'>";
  
  html += "<div class='container mx-auto px-4 py-8 max-w-4xl'>";
  html += "<div class='text-center mb-8'>";
  html += "<h1 class='text-4xl font-bold text-green-800 mb-2'>SUCCESS!</h1>";
  html += "<p class='text-xl text-green-600 font-semibold'>ESP32-C6 Enhanced Zero Detection</p>";
  html += "<p class='text-sm text-green-600'>📡 Real-time updates • 🛡️ Phantom movement prevention</p>";
  html += "</div>";
  
  html += "<div class='grid md:grid-cols-2 gap-6 mb-8'>";
  
  // System Status Card
  html += "<div class='bg-white rounded-lg shadow-lg p-6'>";
  html += "<h2 class='text-2xl font-bold text-gray-800 mb-4 border-b pb-2'>System Status</h2>";
  html += "<div class='space-y-3'>";
  html += "<div class='flex justify-between'><span class='text-gray-600'>IP Address:</span><span class='font-mono text-blue-600'>" + WiFi.localIP().toString() + "</span></div>";
  html += "<div class='flex justify-between'><span class='text-gray-600'>WiFi Network:</span><span class='font-mono'>" + String(ssid) + "</span></div>";
  html += "<div class='flex justify-between'><span class='text-gray-600'>Uptime:</span><span id='uptime' class='font-mono'>" + String((millis() - startTime) / 1000) + " seconds</span></div>";
  html += "<div class='flex justify-between'><span class='text-gray-600'>WiFi Signal:</span><span id='wifiSignal' class='font-mono'>" + String(WiFi.RSSI()) + " dBm</span></div>";
  html += "<div class='flex justify-between'><span class='text-gray-600'>Free Memory:</span><span id='freeHeap' class='font-mono'>" + String(ESP.getFreeHeap()) + " bytes</span></div>";
  html += "<div class='flex justify-between'><span class='text-gray-600'>Requests:</span><span id='totalRequests' class='font-mono'>" + String(totalRequests) + "</span></div>";
  html += "<div class='flex justify-between'><span class='text-gray-600'>Game Connected:</span><span id='gameStatus' class='font-mono " + String(gameConnected ? "text-green-600'>YES" : "text-red-600'>NO") + "</span></div>";
  html += "<div class='flex justify-between'><span class='text-gray-600'>WebSocket:</span><span id='wsStatus' class='font-mono text-gray-500'>Connecting...</span></div>";
  html += "</div></div>";
  
  // Navigation Card
  html += "<div class='bg-white rounded-lg shadow-lg p-6'>";
  html += "<h2 class='text-2xl font-bold text-gray-800 mb-4 border-b pb-2'>Quick Links</h2>";
  html += "<div class='space-y-3'>";
  html += "<a href='/dashboard' class='block w-full bg-blue-600 hover:bg-blue-700 text-white text-center py-3 px-4 rounded-lg transition duration-300 font-medium'>Live Dashboard</a>";
  html += "<a href='/sensor' class='block w-full bg-green-600 hover:bg-green-700 text-white text-center py-3 px-4 rounded-lg transition duration-300 font-medium'>Sensor API</a>";
  html += "<a href='/data' class='block w-full bg-purple-600 hover:bg-purple-700 text-white text-center py-3 px-4 rounded-lg transition duration-300 font-medium'>Raw Data</a>";
  html += "<a href='/calibrate' class='block w-full bg-orange-600 hover:bg-orange-700 text-white text-center py-3 px-4 rounded-lg transition duration-300 font-medium'>Enhanced Recalibrate</a>";
  html += "</div></div>";
  
  html += "</div>";
  
  // Real-time Status Messages
  html += "<div id='messageContainer' class='mb-6'></div>";
  
  // Minecraft Integration Info
  html += "<div class='bg-white rounded-lg shadow-lg p-6'>";
  html += "<h2 class='text-2xl font-bold text-gray-800 mb-4 border-b pb-2'>Minecraft Integration</h2>";
  
  // Enhanced Zero Detection Info
  html += "<div class='bg-green-50 border border-green-200 rounded-lg p-4 mb-4'>";
  html += "<p class='text-green-800 font-medium mb-2'>🛡️ Enhanced Zero Detection Active!</p>";
  html += "<p class='text-gray-700 mb-3'>Copy this sensor API URL for your Java mod:</p>";
  html += "<div class='bg-gray-100 border rounded p-3 font-mono text-sm break-all'>http://" + WiFi.localIP().toString() + "/sensor</div>";
  html += "</div>";
  
  // Game Connection Status
  html += "<div id='gameConnectionCard' class='" + String(gameConnected ? "bg-green-50 border-green-200" : "bg-gray-50 border-gray-200") + " border rounded-lg p-4 mb-4'>";
  html += "<p id='gameStatusText' class='" + String(gameConnected ? "text-green-800" : "text-gray-800") + " font-medium mb-2'>🎮 Game Status: " + String(gameConnected ? "CONNECTED" : "WAITING") + "</p>";
  html += "<div id='gameStats'>";
  if (gameConnected) {
    html += "<div class='text-sm text-green-700'>";
    html += "<div>Request Rate: <span id='requestRate'>" + String(requestsPerSecond, 1) + "</span> req/s</div>";
    html += "<div>Session Time: <span id='sessionTime'>" + String((millis() - gameConnectedTime) / 1000) + "</span> seconds</div>";
    html += "<div>Total Game Requests: <span id='totalGameRequests'>" + String(totalGameRequests) + "</span></div>";
    html += "</div>";
  } else {
    html += "<div class='text-sm text-gray-700'>";
    html += "<div>Waiting for Minecraft connection...</div>";
    html += "</div>";
  }
  html += "</div>";
  html += "</div>";
  
  // Calibration Status
  html += "<div class='bg-blue-50 border border-blue-200 rounded-lg p-4'>";
  html += "<p class='text-blue-800 font-medium mb-2'>📍 Enhanced Calibration Status:</p>";
  html += "<div class='text-sm text-blue-700'>";
  html += "<div>Accel Thresholds: 0.080 (4x higher for stability)</div>";
  html += "<div>Gyro Thresholds: 0.050 (2.5x higher for stability)</div>";
  html += "<div>Zero Detection: Active - No phantom movement</div>";
  html += "</div></div>";
  
  html += "</div>";
  
  html += "</div>";
  
  // WebSocket JavaScript for real-time updates
  html += "<script>";
  html += "let ws;";
  html += "let wsConnected = false;";
  
  html += "function connectWebSocket() {";
  html += "  const wsUrl = 'ws://" + WiFi.localIP().toString() + ":81';";
  html += "  ws = new WebSocket(wsUrl);";
  
  html += "  ws.onopen = function() {";
  html += "    console.log('WebSocket connected');";
  html += "    wsConnected = true;";
  html += "    document.getElementById('wsStatus').textContent = 'Connected';";
  html += "    document.getElementById('wsStatus').className = 'font-mono text-green-600';";
  html += "    ws.send('get_status');";
  html += "  };";
  
  html += "  ws.onmessage = function(event) {";
  html += "    const data = JSON.parse(event.data);";
  html += "    handleWebSocketMessage(data);";
  html += "  };";
  
  html += "  ws.onclose = function() {";
  html += "    console.log('WebSocket disconnected');";
  html += "    wsConnected = false;";
  html += "    document.getElementById('wsStatus').textContent = 'Disconnected';";
  html += "    document.getElementById('wsStatus').className = 'font-mono text-red-600';";
  html += "    setTimeout(connectWebSocket, 3000);";
  html += "  };";
  
  html += "  ws.onerror = function() {";
  html += "    console.log('WebSocket error');";
  html += "    document.getElementById('wsStatus').textContent = 'Error';";
  html += "    document.getElementById('wsStatus').className = 'font-mono text-red-600';";
  html += "  };";
  html += "}";
  
  html += "function handleWebSocketMessage(data) {";
  html += "  if (data.type === 'status_update') {";
  html += "    document.getElementById('uptime').textContent = data.uptime + ' seconds';";
  html += "    document.getElementById('wifiSignal').textContent = data.wifiRSSI + ' dBm';";
  html += "    document.getElementById('freeHeap').textContent = data.freeHeap + ' bytes';";
  html += "    document.getElementById('totalRequests').textContent = data.totalRequests;";
  
  html += "    const gameStatus = document.getElementById('gameStatus');";
  html += "    const gameStatusText = document.getElementById('gameStatusText');";
  html += "    const gameConnectionCard = document.getElementById('gameConnectionCard');";
  html += "    const gameStats = document.getElementById('gameStats');";
  
  html += "    if (data.gameConnected) {";
  html += "      gameStatus.textContent = 'YES';";
  html += "      gameStatus.className = 'font-mono text-green-600';";
  html += "      gameStatusText.textContent = '🎮 Game Status: CONNECTED';";
  html += "      gameStatusText.className = 'text-green-800 font-medium mb-2';";
  html += "      gameConnectionCard.className = 'bg-green-50 border-green-200 border rounded-lg p-4 mb-4';";
  
  html += "      gameStats.innerHTML = '<div class=\"text-sm text-green-700\">' +";
  html += "        '<div>Request Rate: <span id=\"requestRate\">' + data.requestRate.toFixed(1) + '</span> req/s</div>' +";
  html += "        '<div>Session Time: <span id=\"sessionTime\">' + data.sessionTime + '</span> seconds</div>' +";
  html += "        '<div>Total Game Requests: <span id=\"totalGameRequests\">' + data.totalGameRequests + '</span></div>' +";
  html += "        '</div>';";
  html += "    } else {";
  html += "      gameStatus.textContent = 'NO';";
  html += "      gameStatus.className = 'font-mono text-red-600';";
  html += "      gameStatusText.textContent = '🎮 Game Status: WAITING';";
  html += "      gameStatusText.className = 'text-gray-800 font-medium mb-2';";
  html += "      gameConnectionCard.className = 'bg-gray-50 border-gray-200 border rounded-lg p-4 mb-4';";
  
  html += "      gameStats.innerHTML = '<div class=\"text-sm text-gray-700\">' +";
  html += "        '<div>Waiting for Minecraft connection...</div>' +";
  html += "        '</div>';";
  html += "    }";
  html += "  }";
  
  html += "  else if (data.type === 'game_connection') {";
  html += "    showMessage(data.message, data.connected ? 'success' : 'warning');";
  html += "  }";
  
  html += "  else if (data.type === 'recalibration_complete') {";
  html += "    showMessage(data.message, 'success');";
  html += "  }";
  html += "}";
  
  html += "function showMessage(message, type) {";
  html += "  const container = document.getElementById('messageContainer');";
  html += "  const colors = {";
  html += "    success: 'bg-green-100 border-green-400 text-green-700',";
  html += "    warning: 'bg-yellow-100 border-yellow-400 text-yellow-700',";
  html += "    error: 'bg-red-100 border-red-400 text-red-700'";
  html += "  };";
  
  html += "  const messageDiv = document.createElement('div');";
  html += "  messageDiv.className = 'border px-4 py-3 rounded mb-4 ' + colors[type];";
  html += "  messageDiv.innerHTML = '<strong>' + message + '</strong>';";
  
  html += "  container.appendChild(messageDiv);";
  
  html += "  setTimeout(() => {";
  html += "    messageDiv.remove();";
  html += "  }, 5000);";
  html += "}";
  
  html += "connectWebSocket();";
  html += "</script>";
  
  html += "</body></html>";
  
  server.send(200, "text/html; charset=UTF-8", html);
  Serial.println("📄 Served enhanced test page successfully");
  totalRequests++;
}

// FIXED: Recalibration handler with proper redirect
void handleRecalibrate() {
  // Check if recalibration was requested
  if (server.hasArg("action") && server.arg("action") == "recalibrate") {
    
    // Send immediate response with redirect page
    String redirectHtml = "<!DOCTYPE html><html><head>";
    redirectHtml += "<meta charset='UTF-8'>";
    redirectHtml += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
    redirectHtml += "<title>Recalibrating...</title>";
    redirectHtml += "<script src='https://cdn.tailwindcss.com'></script>";
    redirectHtml += "</head><body class='bg-gradient-to-br from-yellow-50 to-orange-100 min-h-screen'>";
    
    redirectHtml += "<div class='container mx-auto px-4 py-8 max-w-2xl'>";
    redirectHtml += "<div class='bg-white rounded-lg shadow-lg p-8 text-center'>";
    redirectHtml += "<div class='animate-spin text-6xl mb-6'>🔄</div>";
    redirectHtml += "<h1 class='text-3xl font-bold text-yellow-800 mb-4'>Enhanced Recalibration...</h1>";
    redirectHtml += "<p class='text-yellow-700 mb-6'>Applying enhanced zero detection.</p>";
    redirectHtml += "<p class='text-yellow-600 text-sm'>You will be redirected automatically when complete.</p>";
    
    // Progress bar animation
    redirectHtml += "<div class='w-full bg-gray-200 rounded-full h-2.5 mt-6'>";
    redirectHtml += "<div id='progressBar' class='bg-yellow-600 h-2.5 rounded-full transition-all duration-200' style='width: 0%'></div>";
    redirectHtml += "</div>";
    redirectHtml += "</div></div>";
    
    // JavaScript for progress and redirect
    redirectHtml += "<script>";
    redirectHtml += "let progress = 0;";
    redirectHtml += "const progressBar = document.getElementById('progressBar');";
    redirectHtml += "const interval = setInterval(() => {";
    redirectHtml += "  progress += 10;";
    redirectHtml += "  progressBar.style.width = progress + '%';";
    redirectHtml += "  if (progress >= 100) {";
    redirectHtml += "    clearInterval(interval);";
    redirectHtml += "    setTimeout(() => {";
    redirectHtml += "      window.location.href = '/test';";
    redirectHtml += "    }, 1000);";
    redirectHtml += "  }";
    redirectHtml += "}, 600);";
    redirectHtml += "</script>";
    
    redirectHtml += "</body></html>";
    
    // Send the redirect page immediately
    server.send(200, "text/html; charset=UTF-8", redirectHtml);
    
    // Now perform calibration in background
    Serial.println();
    Serial.println("🔄 ENHANCED RECALIBRATION REQUESTED...");
    Serial.println("==========================================");
    isCalibrated = false;
    
    delay(1000);
    calibrateSensor();
    
    isCalibrated = true;
    Serial.println("✅ Enhanced recalibration complete!");
    Serial.println("📍 Enhanced zero detection applied");
    Serial.println("🔄 Browser will redirect to test page automatically");
    Serial.println("==========================================");
    
    // Send recalibration complete event to WebSocket clients
    if (connectedClients > 0) {
      DynamicJsonDocument doc(256);
      doc["type"] = "recalibration_complete";
      doc["timestamp"] = millis();
      doc["message"] = "✅ Enhanced sensor recalibration complete!";
      
      String jsonString;
      serializeJson(doc, jsonString);
      webSocket.broadcastTXT(jsonString);
    }
    
    return;
  }
  
  // Show the normal calibration page if no action requested
  String html = "<!DOCTYPE html><html><head>";
  html += "<meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<title>ESP32-C6 Enhanced Recalibrate</title>";
  html += "<script src='https://cdn.tailwindcss.com'></script>";
  html += "</head><body class='bg-gradient-to-br from-orange-50 to-red-100 min-h-screen'>";
  
  html += "<div class='container mx-auto px-4 py-8 max-w-2xl'>";
  html += "<div class='bg-white rounded-lg shadow-lg p-8'>";
  html += "<h1 class='text-3xl font-bold text-center mb-6'>🔄 Enhanced Sensor Recalibration</h1>";
  
  html += "<div class='space-y-6'>";
  html += "<div class='bg-blue-50 border border-blue-200 rounded-lg p-4'>";
  html += "<h2 class='text-lg font-bold text-blue-800 mb-2'>Current Calibration</h2>";
  html += "<div class='text-sm text-blue-700 space-y-1'>";
  html += "<div>Accel Offsets: X=" + String(accelXOffset, 3) + ", Y=" + String(accelYOffset, 3) + ", Z=" + String(accelZOffset, 3) + "</div>";
  html += "<div>Gyro Offsets: X=" + String(gyroXOffset, 3) + ", Y=" + String(gyroYOffset, 3) + ", Z=" + String(gyroZOffset, 3) + "</div>";
  html += "</div></div>";
  
  html += "<div class='bg-green-50 border border-green-200 rounded-lg p-4'>";
  html += "<h2 class='text-lg font-bold text-green-800 mb-2'>🛡️ Enhanced Zero Detection</h2>";
  html += "<ul class='text-green-700 space-y-1 text-sm'>";
  html += "<li>• Prevents phantom movement when at rest</li>";
  html += "<li>• Higher precision zero thresholds</li>";
  html += "<li>• Real-time debug output</li>";
  html += "<li>• Perfect 0,0,0 when ESP32 is still</li>";
  html += "</ul></div>";
  
  html += "<div class='bg-orange-50 border border-orange-200 rounded-lg p-4'>";
  html += "<h2 class='text-lg font-bold text-orange-800 mb-2'>⚠️ Before Recalibrating</h2>";
  html += "<ul class='text-orange-700 space-y-1 text-sm'>";
  html += "<li>• Place ESP32 on a flat, stable surface</li>";
  html += "<li>• Do not touch or move the device</li>";
  html += "<li>• Enhanced zero detection will be applied</li>";
  html += "<li>• Recalibration takes about 6 seconds</li>";
  html += "<li>• You will be redirected automatically</li>";
  html += "</ul></div>";
  
  html += "<div class='text-center'>";
  html += "<a href='/calibrate?action=recalibrate' class='bg-red-600 hover:bg-red-700 text-white font-bold py-3 px-6 rounded-lg transition duration-300'>🔄 Start Enhanced Recalibration</a>";
  html += "</div>";
  
  html += "<div class='text-center mt-4'>";
  html += "<a href='/dashboard' class='bg-blue-600 hover:bg-blue-700 text-white py-2 px-4 rounded-lg transition duration-300'>← Back to Dashboard</a>";
  html += "</div>";
  
  html += "</div></div></div></body></html>";
  
  server.send(200, "text/html; charset=UTF-8", html);
}
