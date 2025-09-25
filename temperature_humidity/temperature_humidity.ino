#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "DHT.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

#define DHTPIN 2
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(9600);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;);
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  dht.begin();
  Serial.println("DHT11 sensor reading...");
}

void loop() {
  delay(2000);

  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("Failed to read from DHT11 sensor!");
    display.clearDisplay();
    display.setCursor(0, 0);
    display.setTextSize(1);
    display.println("Sensor read failed!");
    display.display();
    return;
  }

  Serial.print("Humidity: ");
  Serial.print(humidity);
  Serial.print(" %\t");
  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" *C");

  display.clearDisplay();

  // Temperature Label
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("Temperature:");

  // Temperature Value
  display.setTextSize(2);
  display.setCursor(0, 10);
  display.print(temperature, 2);  // show two decimal places
  display.print(" ");
  display.cp437(true); // Enable extended ASCII for degree symbol
  display.write(248);  // Degree symbol
  display.print("C");

  // Humidity Label
  display.setTextSize(1);
  display.setCursor(0, 35);
  display.print("Humidity:");

  // Humidity Value
  display.setTextSize(2);
  display.setCursor(0, 45);
  display.print(humidity, 2);
  display.print(" %");

  display.display();
}
