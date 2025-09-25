#include <WiFi.h>
#include <Wire.h>
#include "RTClib.h"
#include "time.h"

// Wi-Fi credentials
const char* ssid = "Gourab";
const char* password = "Gourab@15062001";

// NTP Server
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 5 * 3600 + 1800; // +5.5 hours (India)
const int daylightOffset_sec = 0;

RTC_DS3231 rtc;

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Setup I2C for ESP32
  Wire.begin(21, 22);

  // Init RTC
  if (!rtc.begin()) {
    Serial.println("❌ DS3231 not found. Check wiring!");
    while (1);
  }

  Serial.println("✅ DS3231 detected.");

  // Connect to Wi-Fi
  Serial.print("🔌 Connecting to WiFi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ WiFi connected!");

  // Get NTP time
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  struct tm timeinfo;
  if (getLocalTime(&timeinfo)) {
    Serial.println("🌐 NTP time acquired.");

    // Set RTC from NTP time
    rtc.adjust(DateTime(
      timeinfo.tm_year + 1900,
      timeinfo.tm_mon + 1,
      timeinfo.tm_mday,
      timeinfo.tm_hour,
      timeinfo.tm_min,
      timeinfo.tm_sec
    ));

    Serial.println("⏱ RTC updated from NTP.");
  } else {
    Serial.println("❌ Failed to get time from NTP.");
  }
}

void loop() {
  DateTime now = rtc.now();

  int hour = now.hour();
  String ampm = "AM";
  if (hour >= 12) {
    ampm = "PM";
    if (hour > 12) hour -= 12;
  }
  if (hour == 0) hour = 12;

  Serial.printf("📅 Date: %02d/%02d/%04d  🕒 Time: %02d:%02d:%02d %s\n",
                now.day(), now.month(), now.year(),
                hour, now.minute(), now.second(),
                ampm.c_str());

  delay(1000);
}

// Pin connections
// | DS3231 Pin | ESP32 Pin (DOIT Devkit v1 or similar) | Notes                        |
// | ---------- | ------------------------------------- | ---------------------------- |
// | VCC        | **3.3V** or **5V**                    | Most modules are 5V-tolerant |
// | GND        | GND                                   | Ground connection            |
// | SDA        | **GPIO 21**                           | I2C Data                     |
// | SCL        | **GPIO 22**                           | I2C Clock                    |

