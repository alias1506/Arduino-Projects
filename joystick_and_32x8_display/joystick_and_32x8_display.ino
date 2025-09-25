#include <LedControl.h>

// Define LedControl with 4 devices
// (DIN, CLK, CS, number of devices)
LedControl lc = LedControl(11, 13, 10, 4);

// Joystick pins
const int VRx = A0;
const int VRy = A1;

// Position of the point
int x = 0; // range 0 to 31 (0 = leftmost display)
int y = 0; // range 0 to 7

void setup() {
  for (int i = 0; i < 4; i++) {
    lc.shutdown(i, false);
    lc.setIntensity(i, 8);
    lc.clearDisplay(i);
  }

  pinMode(VRx, INPUT);
  pinMode(VRy, INPUT);

  // Draw initial point
  drawPoint(x, y);
}

void loop() {
  // Read joystick
  int xVal = analogRead(VRx);
  int yVal = analogRead(VRy);
  bool moved = false;

  // Fixed: swap left/right direction for x-axis
  if (xVal > 600 && x > 0) {
    x--;
    moved = true;
  } else if (xVal < 400 && x < 31) {
    x++;
    moved = true;
  }

  if (yVal > 600 && y > 0) {
    y--;
    moved = true;
  } else if (yVal < 400 && y < 7) {
    y++;
    moved = true;
  }

  if (moved) {
    clearAll();
    drawPoint(x, y);
    delay(100); // Prevent too fast movement
  }
}

// Draw a point at (x,y) across 4 displays, left to right
void drawPoint(int x, int y) {
  int module = 3 - (x / 8);  // map x=0 to module 3 (leftmost)
  int col = x % 8;
  lc.setLed(module, y, col, true);
}

// Clear all displays
void clearAll() {
  for (int i = 0; i < 4; i++) {
    lc.clearDisplay(i);
  }
}
