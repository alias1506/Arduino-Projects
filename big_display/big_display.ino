#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>

#define TFT_CS     10
#define TFT_RST    8
#define TFT_DC     9

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

void setup() {
  tft.initR(INITR_GREENTAB);  // <-- Try GREENTAB instead of BLACKTAB
  tft.setRotation(1);         // Rotate for wider layout (landscape)
  tft.fillScreen(ST77XX_BLACK);

  tft.setTextSize(2);
  tft.setTextColor(ST77XX_WHITE);

  const char* text = "Hello World";
  int16_t x1, y1;
  uint16_t w, h;
  tft.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);

  int16_t x = (tft.width() - w) / 2;
  int16_t y = (tft.height() - h) / 2;

  tft.setCursor(x, y);
  tft.print(text);
}

void loop() {
  // Nothing here
}

// Ports connections
// | Display Pin | Connect to Arduino Pin                |
// | ----------- | ------------------------------------- |
// | **LED**     | 3V                                    |
// | **SCK**     | D13                                   |
// | **SDA**     | D11 (MOSI)                            |
// | **A0**      | D9                                    |
// | **RESET**   | D8                                    |
// | **CS**      | D10                                   |
// | **GND**     | GND                                   |
// | **VCC**     | 5V                                    |
