#include <SoftwareSerial.h>
#include <TinyGPS++.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

SoftwareSerial gpsSerial(8, 9);  // GPS module connected to pins 8 (RX), 9 (TX)
TinyGPSPlus gps;

LiquidCrystal_I2C lcd(0x27, 16, 2);  // Set your LCD address here

void setup() {
  gpsSerial.begin(9600);
  Serial.begin(9600);

  lcd.init();         // Initialize the LCD
  lcd.backlight();    // Turn on backlight
  lcd.setCursor(0, 0);
  lcd.print("Waiting for");
  lcd.setCursor(0, 1);
  lcd.print("GPS signal...");
}

void loop() {
  while (gpsSerial.available()) {
    char c = gpsSerial.read();
    gps.encode(c);
  }

  if (gps.location.isUpdated()) {
    lcd.clear();

    if (gps.location.isValid()) {
      lcd.setCursor(0, 0);
      lcd.print("Lat:");
      lcd.setCursor(4, 0);
      lcd.print(gps.location.lat(), 6);

      lcd.setCursor(0, 1);
      lcd.print("Lng:");
      lcd.setCursor(4, 1);
      lcd.print(gps.location.lng(), 6);
    } else {
      lcd.setCursor(0, 0);
      lcd.print("Waiting for");
      lcd.setCursor(0, 1);
      lcd.print("valid fix...");
    }
  }
}


// port connections
// | Device            | Pin | Arduino Pin                                          |
// | ----------------- | --- | ---------------------------------------------------- |
// | GPS TX            | →   | Pin 8 (SoftwareSerial RX)                            |
// | GPS RX (optional) | →   | Pin 9 (SoftwareSerial TX) (usually left unconnected) |
// | GPS VCC           | →   | 5V or 3.3V (check your module)                       |
// | GPS GND           | →   | GND                                                  |
// | LCD VCC           | →   | 5V                                                   |
// | LCD GND           | →   | GND                                                  |
// | LCD SDA           | →   | A4 (Arduino SDA)                                     |
// | LCD SCL           | →   | A5 (Arduino SCL)                                     |

