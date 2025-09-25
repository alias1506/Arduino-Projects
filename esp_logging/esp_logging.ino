#include <WiFi.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <DHT.h>
#include <SPI.h>
#include <SD.h>
#include <LiquidCrystal_I2C.h>

// ---------- Configuration ----------
const char* ssid = "Gourab";
const char* password = "Gourab@15062001";
#define DHTPIN 4
#define DHTTYPE DHT11
#define LED_PIN 2
#define SD_CS 5
const long gmtOffset_sec = 19800; // GMT+5:30 (Kolkata)
const int interval = 300000; // 5 minutes in milliseconds

// ---------- Globals ----------
DHT dht(DHTPIN, DHTTYPE);
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", gmtOffset_sec);
LiquidCrystal_I2C lcd(0x27, 16, 2);
File weatherFile;
unsigned long lastLogTime = 0;
unsigned long lastLedTime = 0;
bool ledState = false;
int recordCount = 1;

// ---------- Setup ----------
void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  dht.begin();
  lcd.init();
  lcd.backlight();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Connecting WiFi");

  WiFi.begin(ssid, password);

  int dotIndex = 0;
  String dots = "...               "; // 3 dots + 13 spaces
  unsigned long marqueeTimer = millis();

  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - marqueeTimer >= 300) {
      marqueeTimer = millis();
      lcd.setCursor(0, 1);
      lcd.print(dots.substring(dotIndex, dotIndex + 16));
      dotIndex = (dotIndex + 1) % (dots.length() - 15);
    }
  }

  timeClient.begin();
  while (!timeClient.update()) timeClient.forceUpdate();

  lcd.clear();
  lcd.print("WiFi Connected");
  delay(2000);
  lcd.clear();

  // SD Card Init
  if (!SD.begin(SD_CS)) {
    lcd.clear();
    lcd.print("SD Failed");
    while (1);  // halt
  }

  // Create file with headers if not exists
  if (!SD.exists("/weather.csv")) {
    weatherFile = SD.open("/weather.csv", FILE_WRITE);
    if (weatherFile) {
      weatherFile.println("Slno,Date,Time,Temperature,Humidity");
      weatherFile.close();
    }
  }

  lcd.clear();
}

// ---------- Loop ----------
void loop() {
  unsigned long now = millis();

  // LED Blink every 1 second
  if (now - lastLedTime >= 1000) {
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState);
    lastLedTime = now;
  }

  // Log data every 5 minutes
  if (now - lastLogTime >= interval || lastLogTime == 0) {
    timeClient.update();

    float temp = dht.readTemperature();
    float hum = dht.readHumidity();

    if (isnan(temp) || isnan(hum)) {
      Serial.println("Failed to read from DHT sensor!");
      return;
    }

    // Format date and time safely
    time_t rawTime = timeClient.getEpochTime();
    struct tm* ti = localtime(&rawTime);

    char dateStr[11] = "1970-01-01";
    char timeStr[9]  = "00:00:00";

    if (ti != nullptr) {
      snprintf(dateStr, sizeof(dateStr), "%04d-%02d-%02d", ti->tm_year + 1900, ti->tm_mon + 1, ti->tm_mday);
      snprintf(timeStr, sizeof(timeStr), "%02d:%02d:%02d", ti->tm_hour, ti->tm_min, ti->tm_sec);
    } else {
      Serial.println("Time not ready. Skipping log.");
      return;
    }

    // Save to SD Card
    weatherFile = SD.open("/weather.csv", FILE_APPEND);
    if (weatherFile) {
      weatherFile.printf("%d,%s,%s,%.2f,%.2f\n", recordCount++, dateStr, timeStr, temp, hum);
      weatherFile.close();

      // Show success message
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Successfully");
      lcd.setCursor(0, 1);
      lcd.print("recorded");
      delay(5000);
    } else {
      Serial.println("Failed to open weather.csv");
    }

    lastLogTime = now;
  }

  // Display sine wave animation
  displaySineWave();
}

// ---------- Sine Animation ----------
void displaySineWave() {
  static int frame = 0;
  lcd.clear();
  for (int i = 0; i < 16; i++) {
    int pos = int(1 + sin((frame + i) * 0.5) * 1);  // y = sin(x)
    lcd.setCursor(i, pos);
    lcd.print("*");
  }
  frame++;
  delay(200);
}
