#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

unsigned long previousMillis = 0;
const unsigned long interval = 1000; // 1 second

// Set initial time here (24-hour format)
int hours = 0;
int minutes = 0;
int seconds = 0;

// Timezone offset in seconds (GMT+5:30 = 5*3600 + 30*60 = 19800)
const int timezoneOffset = 19800;

void setup() {
  Serial.begin(9600);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("SSD1306 allocation failed");
    for (;;);
  }
  display.clearDisplay();
  
  // Set your initial time here (UTC time + your timezone)
  // For example, if you start at 00:00:00 UTC, add offset:
  int totalSeconds = timezoneOffset;
  hours = (totalSeconds / 3600) % 24;
  minutes = (totalSeconds % 3600) / 60;
  seconds = totalSeconds % 60;
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    // Increment time by 1 second
    seconds++;
    if (seconds >= 60) {
      seconds = 0;
      minutes++;
    }
    if (minutes >= 60) {
      minutes = 0;
      hours++;
    }
    if (hours >= 24) {
      hours = 0;
    }
    
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(15, 20);

    char timeStr[9];
    sprintf(timeStr, "%02d:%02d:%02d", hours, minutes, seconds);
    display.print(timeStr);
    display.display();
  }
}
