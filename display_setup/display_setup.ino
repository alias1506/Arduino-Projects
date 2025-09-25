#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Set the LCD I2C address and size
LiquidCrystal_I2C lcd(0x27, 16, 2); // For a 16x2 LCD; use 20, 4 if needed

void setup() {
  Wire.begin(21, 22);       // Initialize I2C with custom SDA = 21, SCL = 22 (for ESP32)
  lcd.init();               // Initialize the LCD
  lcd.backlight();          // Turn on the backlight
  lcd.setCursor(0, 0);      // Set cursor to column 0, row 0
  lcd.print("Hello, World!"); // Print "Hello, World!"
}

void loop() {
  // Do nothing or you can add more functionality
}
