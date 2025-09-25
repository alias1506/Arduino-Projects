#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Initialize the LCD at address 0x27, 16 columns and 2 rows
LiquidCrystal_I2C lcd(0x27, 16, 2);

const int sensorPin = 2; // Connect your fingerprint signal pin to D2

void setup() {
  pinMode(sensorPin, INPUT);

  lcd.begin(16, 2); // FIXED: Specify dimensions
  lcd.backlight();  // Turn on backlight

  lcd.setCursor(0, 0);
  lcd.print("Fingerprint:");
}

void loop() {
  int sensorValue = digitalRead(sensorPin);

  lcd.setCursor(0, 1);
  if (sensorValue == HIGH) {
    lcd.print("Status: ON        ");
  } else {
    lcd.print("Status: OFF       ");
  }

  delay(200); // Short delay for readability
}
