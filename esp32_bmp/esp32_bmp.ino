#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>
#include <time.h>

// WiFi Credentials
const char* ssid     = "Gourab";
const char* password = "Gourab@15062001";

// BMP280 Setup
Adafruit_BMP280 bmp;  // I2C address 0x76

// NTP Time for Kolkata (GMT+5:30)
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 19800;
const int daylightOffset_sec = 0;

// Timing
unsigned long lastLogTime = 0;
const unsigned long interval = 5 * 60 * 1000UL; // 5 minutes

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Connect to WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected. IP: " + WiFi.localIP().toString());

  // BMP280 Init
  if (!bmp.begin(0x76)) {
    Serial.println("BMP280 not found!");
    while (1);
  }
  Serial.println("BMP280 initialized.");

  // Configure Time
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  Serial.println("Waiting for NTP time sync...");
  struct tm timeinfo;
  while (!getLocalTime(&timeinfo)) {
    Serial.println("Time sync failed, retrying...");
    delay(2000);
  }
  Serial.println("Time synchronized.");

  logData(); // Log immediately on startup
}

void loop() {
  if (millis() - lastLogTime >= interval) {
    logData();
    lastLogTime = millis();
  }
}

void logData() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    Serial.println("Time not available");
    return;
  }

  char date[11];    // YYYY-MM-DD
  char timeStr[9];  // HH:MM:SS
  strftime(date, sizeof(date), "%Y-%m-%d", &timeinfo);
  strftime(timeStr, sizeof(timeStr), "%H:%M:%S", &timeinfo);

  float temp = bmp.readTemperature();
  float pressure = bmp.readPressure() / 100.0F;

  Serial.print("Date: ");
  Serial.print(date);
  Serial.print(" | Time: ");
  Serial.print(timeStr);
  Serial.print(" | Temperature: ");
  Serial.print(temp, 2);
  Serial.print(" °C | Pressure: ");
  Serial.print(pressure, 2);
  Serial.println(" hPa");
}
