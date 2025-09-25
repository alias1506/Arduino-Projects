#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>

Adafruit_BMP280 bmp; // I2C interface

void setup() {
  Serial.begin(9600);
  while (!Serial); // Wait for serial monitor

  if (!bmp.begin(0x76)) {  // Try 0x76 or 0x77 depending on your module
    Serial.println("BMP280 not found. Check wiring or I2C address!");
    while (1);
  }

  Serial.println("BMP280 Sensor Initialized");
}

void loop() {
  Serial.print("Temperature = ");
  Serial.print(bmp.readTemperature());
  Serial.println(" °C");

  Serial.print("Pressure = ");
  Serial.print(bmp.readPressure() / 100.0F);
  Serial.println(" hPa");

  Serial.print("Approx. Altitude = ");
  Serial.print(bmp.readAltitude(1013.25)); // Adjust sea-level pressure if needed
  Serial.println(" m");

  Serial.println("-------------------------");
  delay(2000);
}
