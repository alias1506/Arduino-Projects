#include <WiFi.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <time.h>

LiquidCrystal_I2C LCD(0x27, 16, 2);  // 16x2 LCD

// Replace with your real WiFi credentials
const char* ssid = "Gourab";
const char* password = "Gourab@15062001";

// NTP and Timezone
#define NTP_SERVER     "pool.ntp.org"
#define UTC_OFFSET     19800      // GMT+5:30 offset in seconds (5 hours and 30 minutes)
#define UTC_OFFSET_DST 0          // No daylight saving

void spinner() {
  static int8_t counter = 0;
  const char* glyphs = "\xa1\xa5\xdb";
  LCD.setCursor(15, 1);
  LCD.print(glyphs[counter++]);
  if (counter == strlen(glyphs)) {
    counter = 0;
  }
}

void printLocalTime() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    LCD.setCursor(0, 1);
    LCD.print("Time Error     ");
    return;
  }

  // Time
  char timeStr[9];  // HH:MM:SS
  strftime(timeStr, sizeof(timeStr), "%H:%M:%S", &timeinfo);
  LCD.setCursor(8, 0);
  LCD.print(timeStr);

  // Date
  char dateStr[17];  // DD/MM/YYYY
  strftime(dateStr, sizeof(dateStr), "%d/%m/%Y", &timeinfo);
  LCD.setCursor(0, 1);
  LCD.print(dateStr);
}

void setup() {
  Serial.begin(115200);
  delay(100);

  // Init I2C and LCD
  Wire.begin(21, 22);
  LCD.init();
  LCD.backlight();

  LCD.setCursor(0, 0);
  LCD.print("Connecting to");
  LCD.setCursor(0, 1);
  LCD.print("WiFi ");

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  // WiFi timeout
  unsigned long startAttemptTime = millis();
  const unsigned long timeout = 15000;

  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < timeout) {
    delay(250);
    spinner();
    Serial.print(".");  // Debugging, print dot to show attempt
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\nWiFi connection failed!");
    LCD.clear();
    LCD.setCursor(0, 0);
    LCD.print("WiFi Failed");
    LCD.setCursor(0, 1);
    LCD.print("Check config!");
    while (true);
  }

  Serial.println("\nWiFi connected!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  LCD.clear();
  LCD.setCursor(0, 0);
  LCD.print("WiFi Connected");
  LCD.setCursor(0, 1);
  LCD.print("Syncing NTP...");

  // Set NTP config
  configTime(UTC_OFFSET, UTC_OFFSET_DST, NTP_SERVER);

  // Wait for time to sync
  struct tm timeinfo;
  int retries = 0;
  const int max_retries = 20;

  while (!getLocalTime(&timeinfo) && retries < max_retries) {
    Serial.println("Waiting for NTP...");
    LCD.setCursor(0, 1);
    LCD.print("Waiting NTP...  ");
    delay(500);
    retries++;
  }

  if (retries == max_retries) {
    Serial.println("NTP Failed");
    LCD.clear();
    LCD.setCursor(0, 0);
    LCD.print("NTP Failed");
    while (true);
  }

  LCD.clear();
}

void loop() {
  printLocalTime();
  delay(1000);
}
