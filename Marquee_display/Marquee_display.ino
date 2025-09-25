#include <MD_Parola.h>
#include <MD_MAX72XX.h>
#include <SPI.h>

// Define hardware type
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW

// Set the number of devices (each 8x8 = 1 device, 4 = 32x8)
#define MAX_DEVICES 4

// Define SPI connections
#define CS_PIN 10   // For Arduino UNO
// #define CS_PIN 5 // For ESP32

// Create Parola object
MD_Parola display = MD_Parola(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);

void setup() {
  display.begin();
  display.setIntensity(5);        // Brightness (0-15)
  display.displayClear();
  display.displayScroll("HELLO WORLD!!!", PA_LEFT, PA_SCROLL_LEFT, 100);
}

void loop() {
  if (display.displayAnimate()) {
    display.displayReset();
  }
}
