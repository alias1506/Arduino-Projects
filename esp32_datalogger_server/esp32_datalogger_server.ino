#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_BMP280.h>
#include "DHT.h"

#define DHTPIN 15
#define DHTTYPE DHT11
#define MQ2_A_PIN 34
#define MQ2_D_PIN 35

Adafruit_BMP280 bmp;
DHT dht(DHTPIN, DHTTYPE);

// Replace with your Wi-Fi credentials
const char* ssid = "Gourab";
const char* password = "Gourab@15062001";

WebServer server(80);

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22); // I2C pins for ESP32

  // Connect to Wi-Fi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.println("\nConnected to WiFi");
  Serial.println(WiFi.localIP());

  // Initialize sensors
  if (!bmp.begin(0x76)) {
    Serial.println("BMP280 not found!");
    while (1);
  }
  dht.begin();
  pinMode(MQ2_D_PIN, INPUT);

  // Define endpoint
  server.on("/data", HTTP_GET, handleSensorData);
  server.begin();
}

void loop() {
  server.handleClient();
}

void handleSensorData() {
  float pressure = bmp.readPressure() / 100.0F;
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  int gasLevel = analogRead(MQ2_A_PIN);
  int gasDigital = digitalRead(MQ2_D_PIN);

  String json = "{";
  json += "\"temp\":" + String(temperature, 1) + ",";
  json += "\"hum\":" + String(humidity, 1) + ",";
  json += "\"pres\":" + String(pressure, 1) + ",";
  json += "\"gas\":" + String(gasLevel) + ",";
  json += "\"alert\":" + String(gasDigital);
  json += "}";

  server.send(200, "application/json", json);
}
