#include <WiFi.h>
#include <TM1637Display.h>
#include <time.h>

// Wi-Fi credentials
const char* ssid     = "Gourab";
const char* password = "Gourab@15062001";

// TM1637 connections
#define CLK 22
#define DIO 21
TM1637Display display(CLK, DIO);

// Timezone for IST (GMT+5:30)
const long gmtOffset_sec = 5 * 3600 + 1800;
const int daylightOffset_sec = 0;

void setup() {
  Serial.begin(115200);
  display.setBrightness(0x0f); // Max brightness
  display.showNumberDec(8888); // Startup test

  // Connect to Wi-Fi
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");

  // Set time via NTP
  configTime(gmtOffset_sec, daylightOffset_sec, "pool.ntp.org", "time.nist.gov");
}

void loop() {
  struct tm timeinfo;

  if (!getLocalTime(&timeinfo)) {
    Serial.println("Failed to obtain time");
    display.showNumberDec(0); // Show error
    delay(1000);
    return;
  }

  // Extract hour and minute
  int hour = timeinfo.tm_hour;
  int minute = timeinfo.tm_min;
  int timeToDisplay = hour * 100 + minute;

  // Show time with colon always on
  display.showNumberDecEx(timeToDisplay, 0b01000000, true); // Colon always ON

  delay(1000); // Update every second
}
