#include <TFT_eSPI.h>
#include <SPI.h>

TFT_eSPI tft = TFT_eSPI();

// Function to draw a detailed person character
void drawPerson(int x, int y, uint16_t color) {
  // Head
  tft.fillCircle(x, y, 8, TFT_PINK);  // Face
  tft.drawCircle(x, y, 8, color);     // Face outline
  
  // Eyes
  tft.fillCircle(x-3, y-2, 1, TFT_BLACK);
  tft.fillCircle(x+3, y-2, 1, TFT_BLACK);
  
  // Smile
  tft.drawLine(x-3, y+3, x+3, y+3, TFT_BLACK);
  
  // Body (shirt/suit)
  tft.fillRect(x-10, y+8, 20, 25, TFT_DARKGREEN);  // Torso
  tft.drawRect(x-10, y+8, 20, 25, color);          // Torso outline
  
  // Tie/collar detail
  tft.drawLine(x, y+8, x, y+20, TFT_NAVY);
  tft.drawLine(x-3, y+10, x, y+15, TFT_NAVY);
  tft.drawLine(x+3, y+10, x, y+15, TFT_NAVY);
  
  // Arms
  // Left arm (bent, pointing)
  tft.fillRect(x-10, y+12, 8, 6, TFT_DARKGREEN);   // Upper arm
  tft.fillRect(x-18, y+12, 8, 6, TFT_DARKGREEN);   // Lower arm
  tft.fillCircle(x-18, y+15, 3, TFT_PINK);         // Hand
  
  // Right arm (down)
  tft.fillRect(x+2, y+12, 8, 15, TFT_DARKGREEN);
  tft.fillCircle(x+6, y+27, 3, TFT_PINK);          // Hand
  
  // Legs (pants)
  tft.fillRect(x-8, y+33, 6, 15, TFT_NAVY);        // Left leg
  tft.fillRect(x+2, y+33, 6, 15, TFT_NAVY);        // Right leg
  
  // Shoes
  tft.fillRect(x-9, y+48, 8, 4, TFT_BLACK);        // Left shoe
  tft.fillRect(x+1, y+48, 8, 4, TFT_BLACK);        // Right shoe
  
  // Document/paper in hand
  tft.fillRect(x-26, y+8, 8, 12, TFT_WHITE);
  tft.drawRect(x-26, y+8, 8, 12, TFT_BLACK);
  tft.drawLine(x-25, y+10, x-20, y+10, TFT_BLACK);
  tft.drawLine(x-25, y+13, x-20, y+13, TFT_BLACK);
  tft.drawLine(x-25, y+16, x-20, y+16, TFT_BLACK);
}

void setup() {
  Serial.begin(115200);
  
  // === CRITICAL: Backlight ON + INSTANT CLEAR ===
  pinMode(4, OUTPUT);
  digitalWrite(4, HIGH);
  
  tft.init();
  tft.setRotation(1);
  
  // DOUBLE CLEAR - prevents flash of old content
  tft.fillScreen(TFT_BLACK);
  tft.fillScreen(TFT_BLACK);
  
  delay(200);
  Serial.println("\n=== TTGO Boot Animation ===");
  
  // ====================================
  // SPLASH SCREEN WITH PERSON
  // ====================================
  
  // Draw person appearing with fade-in
  for(int fade = 0; fade <= 255; fade += 20) {
    tft.fillScreen(TFT_BLACK);
    drawPerson(50, 35, tft.color565(0, fade, fade));
    delay(30);
  }
  
  delay(300);
  
  // Draw "Progress:" text
  tft.setTextSize(2);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setCursor(100, 20);
  tft.println("Progress:");
  
  delay(200);
  
  // ====================================
  // ANIMATED PROGRESS BAR
  // ====================================
  
  int barX = 100;
  int barY = 45;
  int barWidth = 110;
  int barHeight = 15;
  
  // Draw progress bar outline
  tft.drawRect(barX, barY, barWidth, barHeight, TFT_WHITE);
  
  // Animate progress from 0% to 100%
  for(int progress = 0; progress <= 100; progress += 2) {
    // Clear old percentage
    tft.fillRect(100, 65, 110, 20, TFT_BLACK);
    
    // Draw progress bar fill with gradient
    int fillWidth = (barWidth - 4) * progress / 100;
    for(int i = 0; i < fillWidth; i++) {
      uint16_t color = tft.color565(0, 255 - (i*2), i*2);
      tft.drawFastVLine(barX + 2 + i, barY + 2, barHeight - 4, color);
    }
    
    // Draw percentage text
    tft.setTextSize(3);
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.setCursor(125, 65);
    tft.print(progress);
    tft.print("%");
    
    delay(25);
  }
  
  delay(500);
  
  // Draw "OK" and "CANCEL" buttons
  tft.fillRect(100, 95, 45, 22, TFT_DARKGREEN);
  tft.drawRect(100, 95, 45, 22, TFT_WHITE);
  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_DARKGREEN);
  tft.setCursor(115, 103);
  tft.print("OK");
  
  tft.fillRect(155, 95, 55, 22, TFT_MAROON);
  tft.drawRect(155, 95, 55, 22, TFT_WHITE);
  tft.setTextColor(TFT_WHITE, TFT_MAROON);
  tft.setCursor(163, 103);
  tft.print("CANCEL");
  
  delay(1000);
  
  // ====================================
  // FADE OUT SPLASH SCREEN
  // ====================================
  
  for(int fade = 255; fade >= 0; fade -= 25) {
    tft.fillScreen(TFT_BLACK);
    drawPerson(50, 35, tft.color565(0, fade, fade));
    
    tft.setTextSize(2);
    tft.setTextColor(tft.color565(fade, fade, fade), TFT_BLACK);
    tft.setCursor(100, 20);
    tft.print("Progress:");
    
    delay(30);
  }
  
  tft.fillScreen(TFT_BLACK);
  delay(300);
  
  // ====================================
  // MAIN DISPLAY - CENTERED TEXT
  // ====================================
  
  // Draw animated border
  for(int i = 0; i <= 240; i += 10) {
    tft.drawPixel(i, 0, TFT_CYAN);
    tft.drawPixel(239-i, 134, TFT_CYAN);
  }
  for(int i = 0; i <= 135; i += 8) {
    tft.drawPixel(0, i, TFT_CYAN);
    tft.drawPixel(239, 134-i, TFT_CYAN);
  }
  
  tft.drawRect(0, 0, 240, 135, TFT_CYAN);
  tft.drawRect(2, 2, 236, 131, TFT_CYAN);
  
  delay(200);
  
  // Draw corner decorations
  tft.fillCircle(12, 12, 5, TFT_GREEN);
  tft.fillCircle(228, 12, 5, TFT_GREEN);
  tft.fillCircle(12, 123, 5, TFT_GREEN);
  tft.fillCircle(228, 123, 5, TFT_GREEN);
  
  // ====================================
  // CENTERED TEXT
  // ====================================
  
  // "TTGO" - Size 4, centered at x=72
  tft.setTextSize(4);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setCursor(72, 45);
  tft.println("TTGO");
  
  delay(200);
  
  // "V18 OK!" - Size 2, centered at x=78
  tft.setTextSize(2);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.setCursor(78, 80);
  tft.println("V18 OK!");
  
  delay(200);
  
  // "READY" - Size 1, centered at x=105
  tft.setTextSize(1);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setCursor(105, 100);
  tft.println("READY");
  
  // Draw decorative line
  for(int x = 50; x < 190; x += 3) {
    tft.drawPixel(x, 110, TFT_GREEN);
    delay(8);
  }
  
  // Bottom indicator dots
  for(int x = 70; x < 170; x += 15) {
    tft.fillCircle(x, 120, 2, TFT_YELLOW);
    delay(25);
  }
  
  Serial.println("=== Boot Complete! ===");
}

void loop() {
  // Smooth pulsing corner circles
  static int brightness = 100;
  static int direction = 2;
  static unsigned long lastUpdate = 0;
  
  if(millis() - lastUpdate >= 25) {
    lastUpdate = millis();
    
    brightness += direction;
    
    if(brightness >= 255) {
      brightness = 255;
      direction = -2;
    }
    else if(brightness <= 100) {
      brightness = 100;
      direction = 2;
    }
    
    uint16_t color = tft.color565(brightness/3, brightness, 255-brightness);
    
    tft.fillCircle(12, 12, 4, color);
    tft.fillCircle(228, 12, 4, color);
    tft.fillCircle(12, 123, 4, color);
    tft.fillCircle(228, 123, 4, color);
  }
}
