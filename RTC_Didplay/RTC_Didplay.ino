#include <Wire.h>
#include <RTClib.h>
#include <LiquidCrystal_I2C.h>

// I2C pins for ESP32
#define SDA_PIN 21
#define SCL_PIN 22

RTC_DS3231 rtc;
LiquidCrystal_I2C lcd(0x27, 16, 2);  // Change to 0x3F if needed

void setup() {
  Wire.begin(SDA_PIN, SCL_PIN);
  Serial.begin(115200);
  delay(1000);

  if (!rtc.begin()) {
    Serial.println("❌ RTC not found!");
    while (1);
  }

  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("  RTC Clock Init");
  delay(2000);
  lcd.clear();
}

void loop() {
  DateTime now = rtc.now();

  // Convert to 12-hour format with leading zeros
  int hour = now.hour();
  const char* ampm = "AM";
  if (hour >= 12) {
    ampm = "PM";
    if (hour > 12) hour -= 12;
  }
  if (hour == 0) hour = 12;

  // Format date and time strings (leading zeros + compact)
  char dateStr[17];
  snprintf(dateStr, sizeof(dateStr), "Date: %02d/%02d/%02d", now.day(), now.month(), now.year() % 100);

  char timeStr[17];
  snprintf(timeStr, sizeof(timeStr), "Time: %02d:%02d:%02d%s", hour, now.minute(), now.second(), ampm);

  // Display on LCD
  lcd.setCursor(0, 0);
  lcd.print(dateStr);
  lcd.setCursor(0, 1);
  lcd.print(timeStr);

  delay(1000);
}
