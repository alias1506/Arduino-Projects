#include <LiquidCrystal.h>
#include <Wire.h>
#include <RTClib.h>
#include <SD.h>
#include <WiFiS3.h>
#include <ArduinoHttpClient.h>

// ---------- WiFi Setup ----------
char ssid[] = "Gourab";
char pass[] = "Gourab@15062001";
char serverAddress[] = "192.168.0.105"; // IP of your ESP32
int port = 80;

// ---------- LCD ----------
LiquidCrystal lcd(8, 9, 4, 5, 6, 7); // LCD Keypad Shield

// ---------- RTC ----------
RTC_DS1307 rtc;

// ---------- SD Card ----------
const int chipSelect = 10;

// ---------- WiFi Client ----------
WiFiClient wifi;
HttpClient client = HttpClient(wifi, serverAddress, port);

// ---------- Data Buffers ----------
float totalTemp = 0, totalHum = 0, totalPres = 0, totalGas = 0;
int sampleCount = 0;
unsigned long lastLogMillis = 0;
const unsigned long logInterval = 5UL * 60UL * 1000UL; // 5 minutes

void setup() {
  Serial.begin(115200);
  Wire.begin();

  // LCD Init
  lcd.begin(16, 2);
  lcd.print("Initializing...");
  delay(1000);

  // RTC Init
  if (!rtc.begin()) {
    lcd.clear(); lcd.print("RTC error!");
    while (1);
  }
  if (!rtc.isrunning()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  // SD Init
  if (!SD.begin(chipSelect)) {
    lcd.clear(); lcd.print("SD init fail!");
    while (1);
  }

  // WiFi Init
  lcd.clear(); lcd.print("WiFi connect...");
  while (WiFi.begin(ssid, pass) != WL_CONNECTED) {
    delay(500);
    lcd.print(".");
  }

  lcd.clear(); lcd.print("System Ready");
  delay(1000);
}

void loop() {
  lcd.clear();
  lcd.print("Receiving data...");
  Serial.println("Requesting /data");

  client.get("/data");
  int statusCode = client.responseStatusCode();
  String response = client.responseBody();

  if (statusCode == 200) {
    float temp = extractValue(response, "\"temp\":");
    float hum = extractValue(response, "\"hum\":");
    float pres = extractValue(response, "\"pres\":");
    float gas = extractValue(response, "\"gas\":");

    totalTemp += temp;
    totalHum += hum;
    totalPres += pres;
    totalGas += gas;
    sampleCount++;

    Serial.print("Sample "); Serial.println(sampleCount);
  } else {
    lcd.clear(); lcd.print("HTTP Error: ");
    lcd.setCursor(0, 1); lcd.print(statusCode);
    delay(2000);
    return;
  }

  if (millis() - lastLogMillis >= logInterval) {
    float avgTemp = totalTemp / sampleCount;
    float avgHum = totalHum / sampleCount;
    float avgPres = totalPres / sampleCount;
    float avgGas = totalGas / sampleCount;

    DateTime now = rtc.now();
    String dataLine = String(now.timestamp(DateTime::TIMESTAMP_DATE)) + "," +
                      String(now.timestamp(DateTime::TIMESTAMP_TIME)) + "," +
                      String(avgTemp, 1) + "," +
                      String(avgHum, 1) + "," +
                      String(avgPres, 1) + "," +
                      String(avgGas, 0);

    File logFile = SD.open("log.csv", FILE_WRITE);
    if (logFile) {
      logFile.println(dataLine);
      logFile.close();
      Serial.println("Data logged: " + dataLine);
      lcd.clear();
      lcd.print("Data logged");
      lcd.setCursor(0, 1);
      lcd.print("successfully");
    } else {
      lcd.clear();
      lcd.print("SD write error!");
      Serial.println("SD write error!");
    }

    // Reset for next round
    totalTemp = totalHum = totalPres = totalGas = 0;
    sampleCount = 0;
    lastLogMillis = millis();
    delay(2000);
  }

  delay(5000); // Delay before next data fetch
}

// ----------- JSON Helper -----------
float extractValue(String data, String key) {
  int startIndex = data.indexOf(key);
  if (startIndex == -1) return 0;
  startIndex += key.length();
  int endIndex = data.indexOf(",", startIndex);
  if (endIndex == -1) endIndex = data.indexOf("}", startIndex);
  return data.substring(startIndex, endIndex).toFloat();
}
