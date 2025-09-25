#include <WiFi.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <SPI.h>
#include <SdFat.h>
#include <DHT.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BMP280.h>

// === Pin Config ===
#define DHTPIN 4
#define DHTTYPE DHT22
#define SD_CS 5
#define LED_PIN 2

// === SPI for SD ===
SPIClass spiSD(VSPI);

// === Objects ===
DHT dht(DHTPIN, DHTTYPE);
Adafruit_BMP280 bmp;
Adafruit_SSD1306 display(128, 64, &Wire, -1);
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 19800);  // GMT+5:30

SdFat32 sd;
File32 dataFile;

// === WiFi Credentials ===
const char* ssid = "Gourab";
const char* password = "Gourab@15062001";

// === Timing ===
unsigned long lastLogTime = 0;
const unsigned long logInterval = 5 * 60 * 1000; // 5 minutes
unsigned long lastBlinkTime = 0;
bool ledState = false;

// === Serial Number Tracker ===
int serialNumber = 1;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  // Initialize OLED
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 10);
  display.println("OLED Ready");
  display.display();
  delay(1000);

  dht.begin();

  // BMP280 Init
  if (!bmp.begin(0x76) && !bmp.begin(0x77)) {
    Serial.println("BMP280 not found!");
    displayError("BMP280 Error");
    while (1);
  }

  // Connect to WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    displayConnectingWiFi();
    delay(500);
  }

  Serial.println("WiFi connected.");
  timeClient.begin();
  timeClient.update();

  // Initialize SPI and SD Card
  spiSD.begin(18, 19, 23, SD_CS); // SCK, MISO, MOSI, CS
  SdSpiConfig spiConfig(SD_CS, DEDICATED_SPI, SD_SCK_MHZ(10), &spiSD);

  if (!sd.begin(spiConfig)) {
    Serial.println("SD card initialization failed!");
    displayError("SD Init Fail");
    while (true);
  }
  Serial.println("SD card initialized successfully.");

  // Prepare CSV file
  if (!sd.exists("/weather_details.csv")) {
    dataFile = sd.open("/weather_details.csv", FILE_WRITE);
    if (dataFile) {
      dataFile.println("SlNo,Date,Time,Temperature,Humidity,Pressure");
      dataFile.close();
    }
  } else {
    dataFile = sd.open("/weather_details.csv", FILE_READ);
    while (dataFile.available()) {
      if (dataFile.read() == '\n') {
        serialNumber++;
      }
    }
    dataFile.close();
  }

  displaySuccess("System Ready");
}

void loop() {
  timeClient.update();
  unsigned long now = millis();

  // Blink LED every 1s
  if (now - lastBlinkTime > 1000) {
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState);
    lastBlinkTime = now;
  }

  // Log every 5 minutes
  if ((now - lastLogTime >= logInterval) && lastLogTime != 0) {
    lastLogTime = now;

    float temp = bmp.readTemperature();
    float pressure = bmp.readPressure() / 100.0;
    float humidity = dht.readHumidity();

    if (isnan(temp) || isnan(pressure) || isnan(humidity) ||
        isinf(temp) || isinf(pressure) || isinf(humidity)) {
      Serial.println("Invalid sensor reading. Skipping log.");
      displayError("Invalid Data");
      return;
    }

    String dateStr = getDateString();
    String timeStr = getTimeString();

    dataFile = sd.open("/weather_details.csv", FILE_WRITE);
    if (dataFile) {
      dataFile.printf("%d,%s,%s,%.2f,%.2f,%.2f\n",
                      serialNumber, dateStr.c_str(), timeStr.c_str(),
                      temp, humidity, pressure);
      dataFile.close();
      serialNumber++;
      Serial.println("Data logged successfully.");
    } else {
      Serial.println("Failed to open file for writing.");
      displayError("File Write Err");
    }

    displaySuccess("Data Stored!");
    delay(3000);
    showHappyFace();
  }

  // Set initial log time
  if (lastLogTime == 0) {
    lastLogTime = now;
  }
}

// === Helper Functions ===

String getDateString() {
  time_t rawTime = timeClient.getEpochTime();
  struct tm* ti = localtime(&rawTime);
  char buf[11];
  sprintf(buf, "%04d-%02d-%02d", ti->tm_year + 1900, ti->tm_mon + 1, ti->tm_mday);
  return String(buf);
}

String getTimeString() {
  time_t rawTime = timeClient.getEpochTime();
  struct tm* ti = localtime(&rawTime);
  char buf[9];
  sprintf(buf, "%02d:%02d:%02d", ti->tm_hour, ti->tm_min, ti->tm_sec);
  return String(buf);
}

void displayConnectingWiFi() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 20);
  display.println("Connecting to WiFi...");
  display.display();
}

void displayError(String msg) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 30);
  display.println(msg);
  display.display();
}

void displaySuccess(String msg) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 10);
  display.println(msg);

  // Draw tick
  display.drawCircle(64, 40, 15, SSD1306_WHITE);
  display.drawLine(58, 40, 63, 45, SSD1306_WHITE);
  display.drawLine(63, 45, 72, 35, SSD1306_WHITE);
  display.display();
}

void showHappyFace() {
  display.clearDisplay();
  display.drawCircle(64, 32, 30, SSD1306_WHITE); // Face
  display.fillCircle(54, 24, 3, SSD1306_WHITE);  // Left eye
  display.fillCircle(74, 24, 3, SSD1306_WHITE);  // Right eye

  for (int i = 45; i < 85; i++) {
    int x = i;
    int y = 44 + sin((i - 45) * PI / 40) * 6;
    display.drawPixel(x, y, SSD1306_WHITE);
  }
  display.display();
}
