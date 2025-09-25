#include <TM1637Display.h>

// Define CLK and DIO pins
#define CLK 2
#define DIO 3

TM1637Display display(CLK, DIO);

void setup() {
  display.setBrightness(0x0f); // Set brightness to maximum
}

void loop() {
  for (int i = 30; i >= 0; i--) {
    display.showNumberDec(i, true, 4); // Display number, leading zeros on
    delay(1000); // Wait 1 second
  }

  // Optional: Show "done" at the end (using segments)
  uint8_t done[] = {
    SEG_D | SEG_E | SEG_G | SEG_C,        // d
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F, // O
    SEG_C | SEG_E | SEG_G,                // n
    SEG_A | SEG_D | SEG_E | SEG_F | SEG_G // E
  };
  display.setSegments(done);
  while (1); // Stop the loop
}
