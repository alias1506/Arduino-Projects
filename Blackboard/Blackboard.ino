#include <Adafruit_GFX.h>    // Core graphics library
#include <Adafruit_TFTLCD.h> // Hardware-specific library
#include <TouchScreen.h>     // Touch library

// Pin definitions for the display
#define LCD_CS A3
#define LCD_CD A2
#define LCD_WR A1
#define LCD_RD A0
#define LCD_RESET A4

// Touch screen pins and settings
#define YP A3   // must be an analog pin, use "An" notation!
#define XM A2   // must be an analog pin, use "An" notation!
#define YM 9    // can be a digital pin
#define XP 8    // can be a digital pin

// Calibration values for your touchscreen (adjust if needed)
#define TS_MINX 150
#define TS_MAXX 920
#define TS_MINY 120
#define TS_MAXY 940

#define MINPRESSURE 10
#define MAXPRESSURE 1000

TouchScreen ts = TouchScreen(XP, YP, XM, YM, 300);
Adafruit_TFTLCD tft(LCD_CS, LCD_CD, LCD_WR, LCD_RD, LCD_RESET);

void setup() {
  Serial.begin(9600);
  tft.reset();
  tft.begin(0x9341); // Replace with your display driver ID
  tft.setRotation(1); // Landscape
  tft.fillScreen(0x0000); // Black background

  tft.setCursor(10, 10);
  tft.setTextColor(0xFFFF); // White
  tft.setTextSize(2);
  tft.println("Blackboard");
}

void loop() {
  TSPoint p = ts.getPoint();

  if (p.z > MINPRESSURE && p.z < MAXPRESSURE) {
    // Restore pin modes after touch
    pinMode(XM, OUTPUT);
    pinMode(YP, OUTPUT);

    // Corrected mapping for rotation(1)
    int x = map(p.y, TS_MINY, TS_MAXY, 0, tft.width());     // X = p.y
    int y = map(p.x, TS_MINX, TS_MAXX, 0, tft.height());    // Y = p.x, now correctly mapped

    // Constrain to screen bounds
    x = constrain(x, 0, tft.width() - 1);
    y = constrain(y, 0, tft.height() - 1);

    // Draw chalk dot
    tft.fillCircle(x, y, 3, 0xFFFF);
  }
}
