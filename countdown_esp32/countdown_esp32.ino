#include <TM1637Display.h>

// Define the connections pins
#define CLK 22
#define DIO 21

TM1637Display display(CLK, DIO);

void setup() {
  display.setBrightness(0x0f);  // Max brightness
}

void loop() {
  for (int seconds = 30; seconds >= 0; seconds--) {
    int minutes = seconds / 60;
    int secs = seconds % 60;
    
    // Format MM:SS as MMSS
    int timeToDisplay = minutes * 100 + secs;

    display.showNumberDecEx(timeToDisplay, 0b01000000, true); // colon on

    delay(1000);
  }

  // Optional: clear display after countdown
  display.clear();
  while (1);  // Stop the loop
}
