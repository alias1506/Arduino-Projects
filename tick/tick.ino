#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET     -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void setup() {
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    for (;;); // Don't proceed, loop forever
  }

  display.clearDisplay();

  // Draw a big tick mark manually
  // First line: lower part of the tick
  display.drawLine(35, 40, 50, 55, SSD1306_WHITE);

  // Second line: upper part of the tick
  display.drawLine(50, 55, 90, 15, SSD1306_WHITE);

  display.display();
}

void loop() {
  // Do nothing
}
