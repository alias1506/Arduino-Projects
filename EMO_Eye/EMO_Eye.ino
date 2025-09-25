#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void setup() {
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  randomSeed(analogRead(0));  // Seed random generator
}

void loop() {
  int expression = random(0, 5);  // Random number from 0 to 4

  switch (expression) {
    case 0:
      drawNeutral();
      break;
    case 1:
      drawHappy();
      break;
    case 2:
      drawSad();
      break;
    case 3:
      drawAngry();
      break;
    case 4:
      drawSurprised();
      break;
  }

  delay(2000);  // Hold the expression for 2 seconds
}

void drawEyes(int leftX, int rightX, int eyeY, int eyeSize) {
  display.fillCircle(leftX, eyeY, eyeSize, SSD1306_WHITE);   // Left eye
  display.fillCircle(rightX, eyeY, eyeSize, SSD1306_WHITE);  // Right eye
}

void drawNeutral() {
  display.clearDisplay();
  drawEyes(40, 88, 32, 8);
  display.drawLine(54, 50, 74, 50, SSD1306_WHITE); // Straight mouth
  display.display();
}

void drawHappy() {
  display.clearDisplay();
  drawEyes(40, 88, 28, 8);
  display.drawLine(34, 40, 46, 42, SSD1306_WHITE);  // smile eyebrow left
  display.drawLine(82, 42, 94, 40, SSD1306_WHITE);  // smile eyebrow right
  drawArcSmile(64, 50, 10); // smiling mouth
  display.display();
}

void drawSad() {
  display.clearDisplay();
  drawEyes(40, 88, 36, 8);
  display.drawLine(34, 48, 46, 46, SSD1306_WHITE);  // frown brow left
  display.drawLine(82, 46, 94, 48, SSD1306_WHITE);  // frown brow right
  drawArcFrown(64, 54, 10); // sad mouth
  display.display();
}

void drawAngry() {
  display.clearDisplay();
  drawEyes(40, 88, 32, 8);
  display.drawLine(32, 24, 48, 30, SSD1306_WHITE);  // angry brow left
  display.drawLine(96, 24, 80, 30, SSD1306_WHITE);  // angry brow right
  display.fillRect(54, 52, 20, 4, SSD1306_WHITE);   // gritted teeth mouth
  display.display();
}

void drawSurprised() {
  display.clearDisplay();
  display.drawCircle(40, 32, 8, SSD1306_WHITE);  // Left open eye
  display.drawCircle(88, 32, 8, SSD1306_WHITE);  // Right open eye
  display.drawCircle(64, 52, 5, SSD1306_WHITE);  // round mouth
  display.display();
}

// Helper function for a smile (approx. half-circle)
void drawArcSmile(int x, int y, int r) {
  for (int i = -r; i <= r; i++) {
    int j = (int)(sqrt(r * r - i * i) / 2.0);  // lower arc
    display.drawPixel(x + i, y + j, SSD1306_WHITE);
  }
}

// Helper function for a frown (inverted half-circle)
void drawArcFrown(int x, int y, int r) {
  for (int i = -r; i <= r; i++) {
    int j = (int)(-sqrt(r * r - i * i) / 2.0);  // upper arc
    display.drawPixel(x + i, y + j, SSD1306_WHITE);
  }
}
