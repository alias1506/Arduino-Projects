#include <AnimatedGIF.h>
#include <TFT_eSPI.h>
#include <SPI.h>
#include "gif.h"

AnimatedGIF gif;
TFT_eSPI tft = TFT_eSPI();

int gifOffsetX = 0;
int gifOffsetY = 29;

void GIFDraw(GIFDRAW *pDraw) {
  uint8_t *s;
  uint16_t *d, *usPalette, usTemp[320];
  int x, y, iWidth;

  iWidth = pDraw->iWidth;
  if (iWidth > 240) iWidth = 240;

  usPalette = pDraw->pPalette;
  y = pDraw->iY + pDraw->y + gifOffsetY;

  s = pDraw->pPixels;
  if (pDraw->ucDisposalMethod == 2) {
    for (x = 0; x < iWidth; x++) {
      if (s[x] == pDraw->ucTransparent)
        s[x] = pDraw->ucBackground;
    }
    pDraw->ucHasTransparency = 0;
  }

  if (pDraw->ucHasTransparency) {
    uint8_t *pEnd, c, ucTransparent = pDraw->ucTransparent;
    int x, iCount;
    pEnd = s + iWidth;
    x = 0;
    iCount = 0;
    while (x < iWidth) {
      c = ucTransparent - 1;
      d = usTemp;
      while (c != ucTransparent && s < pEnd) {
        c = *s++;
        if (c == ucTransparent) {
          s--;
        } else {
          *d++ = usPalette[c];
          iCount++;
        }
      }
      if (iCount) {
        tft.pushImage(pDraw->iX + x + gifOffsetX, y, iCount, 1, (uint16_t*)usTemp);
        x += iCount;
        iCount = 0;
      }
      c = ucTransparent;
      while (c == ucTransparent && s < pEnd) {
        c = *s++;
        if (c == ucTransparent)
          iCount++;
        else
          s--;
      }
      if (iCount) {
        x += iCount;
        iCount = 0;
      }
    }
  } else {
    s = pDraw->pPixels;
    for (x = 0; x < iWidth; x++) {
      usTemp[x] = usPalette[*s++];
    }
    tft.pushImage(pDraw->iX + gifOffsetX, y, iWidth, 1, (uint16_t*)usTemp);
  }
}

void setup() {
  // *** TURN OFF BACKLIGHT FIRST - This hides the red box flash ***
  pinMode(4, OUTPUT);
  digitalWrite(4, LOW);  // Backlight OFF during initialization
  
  Serial.begin(115200);
  
  // Initialize display while backlight is off
  tft.init();
  tft.setRotation(1);
  
  // Clear screen multiple times while backlight is still off
  tft.fillScreen(TFT_BLACK);
  tft.fillScreen(TFT_BLACK);
  tft.fillScreen(TFT_BLACK);
  tft.fillScreen(TFT_BLACK);
  tft.fillScreen(TFT_BLACK);
  
  delay(100);  // Let everything settle
  
  // NOW turn on backlight - screen is already black
  digitalWrite(4, HIGH);
  
  Serial.println("=== TTGO GIF Display ===");
  
  gif.begin(BIG_ENDIAN_PIXELS);
  
  // One more clear to be safe
  tft.fillScreen(TFT_BLACK);
}

void loop() {
  if (gif.open((uint8_t *)ezgif_com_resize, sizeof(ezgif_com_resize), GIFDraw)) {
    
    // Clear before playing
    tft.fillScreen(TFT_BLACK);
    
    while (gif.playFrame(true, NULL)) {
      delay(50);
    }
    
    gif.close();
  }
  
  delay(10);
}
