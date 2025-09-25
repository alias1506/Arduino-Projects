#include <SdFat.h>

// Chip select pin for SPI — use D10 for Uno
const uint8_t chipSelect = 10;

// SdFat object
SdFat sd;

void setup() {
  Serial.begin(9600);
  while (!Serial) {
    // Wait for serial monitor (for Leonardo, Micro)
  }

  Serial.println("Initializing SD card with SdFat...");

  // Try very slow SPI clock (1 MHz) to improve compatibility
  if (!sd.begin(chipSelect, SD_SCK_MHZ(1))) {
    Serial.println("SdFat init failed!");
    sd.initErrorPrint();  // Print detailed error message
    return;
  }

  Serial.println("SdFat init successful!");
}

void loop() {
  // Nothing to do here
}
