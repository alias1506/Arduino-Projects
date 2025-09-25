#include <WiFiS3.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <RTClib.h>
#include <LiquidCrystal.h>

// WiFi credentials
const char* ssid     = "Gourab";
const char* password = "Gourab@15062001";

// NTP and RTC setup
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 19800, 60000); // 19800 sec = GMT+5:30
RTC_DS3231 rtc;

// LCD setup (RS, E, D4, D5, D6, D7)
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2);
  lcd.print("Connecting WiFi");

  // Connect to Wi-Fi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }

  lcd.clear();
  lcd.print("WiFi Connected");

  // Start NTP
  timeClient.begin();
  while (!timeClient.update()) {
    timeClient.forceUpdate();
  }

  // Sync RTC with NTP
  rtc.begin();
  rtc.adjust(DateTime(timeClient.getEpochTime()));

  lcd.clear();
  lcd.print("RTC Updated");
  delay(2000);
  lcd.clear();
}

void loop() {
  DateTime now = rtc.now();

  // Format and display Date
  lcd.setCursor(0, 0);
  lcd.print("Date:");
  lcd.setCursor(6, 0);
  if (now.day() < 10) lcd.print("0");
  lcd.print(now.day());
  lcd.print("-");
  if (now.month() < 10) lcd.print("0");
  lcd.print(now.month());
  lcd.print("-");
  lcd.print(now.year());

  // Format and display Time
  lcd.setCursor(0, 1);
  lcd.print("Time:");
  lcd.setCursor(6, 1);
  if (now.hour() < 10) lcd.print("0");
  lcd.print(now.hour());
  lcd.print(":");
  if (now.minute() < 10) lcd.print("0");
  lcd.print(now.minute());
  lcd.print(":");
  if (now.second() < 10) lcd.print("0");
  lcd.print(now.second());

  delay(1000); // Update every second
}
