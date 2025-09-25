#include <SPI.h>
#include <SdFat.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>
#include <LiquidCrystal_I2C.h>

// Pins
const uint8_t chipSelect = 10;

// Initialize SD and BMP280
SdFat sd;
SdFile dataFile;
Adafruit_BMP280 bmp;

// Initialize LCD at I2C address 0x27 (common for many modules)
LiquidCrystal_I2C lcd(0x27, 16, 2);

#define SEALEVELPRESSURE_HPA (1013.25)

const unsigned long logInterval = 600000; // 10 minutes
unsigned long previousMillis = 0;
unsigned long lcdDisplayMillis = 0;
bool showMessage = false;

uint32_t entryCount = 0;  // Track number of entries

// Function to find last entry count from file
uint32_t getLastEntryCount() {
  if (!dataFile.open("data.csv", O_READ)) {
    return 0; // File doesn't exist or can't open
  }

  // Seek near the end of file to find last line
  int32_t fileSize = dataFile.fileSize();
  if (fileSize < 20) { // File too small to have entries
    dataFile.close();
    return 0;
  }

  // Read last 128 bytes or less
  int32_t readSize = min(128, fileSize);
  dataFile.seekSet(fileSize - readSize);

  char buf[129];
  int bytesRead = dataFile.read(buf, readSize);
  buf[bytesRead] = '\0';

  dataFile.close();

  // Find last line (after last '\n')
  char *lastLine = strrchr(buf, '\n');
  if (!lastLine) {
    lastLine = buf; // only one line
  } else {
    lastLine++; // move past newline
  }

  // Parse the first number (entry count) in lastLine
  uint32_t lastEntry = 0;
  sscanf(lastLine, "%lu,", &lastEntry);

  return lastEntry;
}

void setup() {
  Serial.begin(9600);
  while (!Serial) {}

  Wire.begin();

  // Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Starting...");

  // Initialize BMP280 (address may vary; change if needed)
  if (!bmp.begin(0x76)) {
    Serial.println("BMP280 not found!");
    lcd.clear();
    lcd.print("BMP280 error!");
    while (1);
  }

  // Initialize SD card
  if (!sd.begin(chipSelect, SD_SCK_MHZ(50))) {
    Serial.println("SD init failed!");
    lcd.clear();
    lcd.print("SD init failed!");
    while (1);
  }

  Serial.println("SD initialized.");
  lcd.clear();
  lcd.print("SD Initialized");

  // Check if file exists and write header if empty
  if (!dataFile.open("data.csv", FILE_WRITE)) {
    Serial.println("Open file failed!");
    lcd.clear();
    lcd.print("File open err!");
    while (1);
  }

  if (dataFile.fileSize() == 0) {
    dataFile.println("Entry,Timestamp(ms),Temp(C),Pressure(hPa),Altitude(m)");
    dataFile.sync();
  }
  dataFile.close();

  // Load last entry count
  entryCount = getLastEntryCount();
  Serial.print("Starting from entry #: ");
  Serial.println(entryCount);

  delay(2000);
  lcd.clear();
  lcd.print("Ready to log");
}

void loop() {
  unsigned long currentMillis = millis();

  // If it’s time to log data
  if (currentMillis - previousMillis >= logInterval) {
    previousMillis = currentMillis;

    if (!dataFile.open("data.csv", FILE_WRITE)) {
      Serial.println("Failed to open data.csv");
      lcd.clear();
      lcd.print("File open error");
      delay(2000);
      return;
    }

    float temperature = bmp.readTemperature();
    float pressure = bmp.readPressure() / 100.0F;
    float altitude = bmp.readAltitude(SEALEVELPRESSURE_HPA);
    unsigned long timestamp = currentMillis;

    entryCount++;  // increment entry number

    Serial.print("Entry #: "); Serial.print(entryCount);
    Serial.print(", Time(ms): "); Serial.print(timestamp);
    Serial.print(", Temp(C): "); Serial.print(temperature);
    Serial.print(", Pressure(hPa): "); Serial.print(pressure);
    Serial.print(", Altitude(m): "); Serial.println(altitude);

    // Write CSV data with entry count
    dataFile.print(entryCount);
    dataFile.print(",");
    dataFile.print(timestamp);
    dataFile.print(",");
    dataFile.print(temperature, 2);
    dataFile.print(",");
    dataFile.print(pressure, 2);
    dataFile.print(",");
    dataFile.println(altitude, 2);

    dataFile.sync();
    dataFile.close();

    // Show message on LCD
    lcd.clear();
    lcd.print("Data Logged ");
    lcd.print(entryCount);
    showMessage = true;
    lcdDisplayMillis = currentMillis;
  }

  // Clear message after 3 seconds
  if (showMessage && (currentMillis - lcdDisplayMillis >= 3000)) {
    lcd.clear();
    lcd.print("Waiting to log");
    showMessage = false;
  }
}


// | BMP280 Pin | Arduino Pin   |
// | ---------- | ------------- |
// | VCC        | 3.3V          |
// | GND        | GND           |
// | SCL        | A5            |
// | SDA        | A4            |
// | CSB        | Not connected |
// | SDO        | Not connected |
// | SD Card Module Pin | Arduino Pin |
// | ------------------ | ----------- |
// | VCC                | 5V          |
// | GND                | GND         |
// | MISO               | 12          |
// | MOSI               | 11          |
// | SCK                | 13          |
// | CS                 | 10          |
// | Pin            | Connect to Arduino Pin |
// | **LCD SDA**    | A4 (SDA)               |
// | **LCD SCL**    | A5 (SCL)               |
// | **LCD VCC**    | 5V                     |
// | **LCD GND**    | GND                    |


