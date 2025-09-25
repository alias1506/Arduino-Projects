#include <WiFiS3.h>
#include <WiFiUdp.h>
#include <TimeLib.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>

// TFT pins
#define TFT_CS     10
#define TFT_DC     9
#define TFT_RST    8

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

// WiFi credentials
const char* ssid = "Gourab";
const char* password = "Gourab@15062001";

// ESP32 settings
const char* host = "192.168.0.103"; // ESP32 IP address
const int port = 80;

// NTP
WiFiUDP udp;
const char* ntpServer = "pool.ntp.org";
const int NTP_PACKET_SIZE = 48;
byte packetBuffer[NTP_PACKET_SIZE];

// Sensor values
float temperature = 0.0;
float humidity = 0.0;

// Timezone for IST (GMT +5:30)
const long GMT_OFFSET = 19800;

void setup() {
  Serial.begin(115200);
  delay(500);

  // Initialize TFT with correct tab (try GREENTAB first)
  tft.initR(INITR_GREENTAB);
  tft.setRotation(1);  // Landscape
  tft.fillScreen(ST77XX_BLACK);

  drawStaticLayout();

  // Connect WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  Serial.println("\nConnected!");

  // Sync NTP time
  unsigned long epoch = getNtpTime();
  if (epoch > 0) {
    setTime(epoch + GMT_OFFSET);
    Serial.println("Time synchronized");
  } else {
    Serial.println("NTP sync failed");
  }
}

void loop() {
  updateDateTime();

  if (getSensorData()) {
    updateSensorDisplay();
  } else {
    Serial.println("Failed to get sensor data");
  }

  delay(5000); // every 5 sec
}

void drawStaticLayout() {
  tft.fillScreen(ST77XX_BLACK); // Clear everything

  tft.setTextSize(1);
  tft.setTextColor(ST77XX_RED);
  tft.setCursor(5, 25);
  tft.print("TEMP:");

  tft.setTextColor(ST77XX_CYAN);
  tft.setCursor(5, 60);
  tft.print("HUMID:");

  // Green status circle (connected)
  tft.fillCircle(120, 120, 4, ST77XX_GREEN);
}

void updateSensorDisplay() {
  // Temperature
  tft.fillRect(60, 25, 60, 10, ST77XX_BLACK);
  tft.setCursor(60, 25);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);
  tft.print(temperature, 1);
  tft.print((char)247); // ° symbol
  tft.print("C");

  // Humidity
  tft.fillRect(60, 60, 60, 10, ST77XX_BLACK);
  tft.setCursor(60, 60);
  tft.print(humidity, 0);
  tft.print(" %");
}

void updateDateTime() {
  char buffer[30];
  sprintf(buffer, "%02d-%02d-%04d %02d:%02d", day(), month(), year(), hour(), minute());

  tft.fillRect(0, 0, 160, 10, ST77XX_BLACK); // Clear time bar
  tft.setCursor(10, 0);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);
  tft.print(buffer);
}

bool getSensorData() {
  WiFiClient client;
  if (client.connect(host, port)) {
    client.println("GET / HTTP/1.1");
    client.println("Host: ESP32");
    client.println("Connection: close");
    client.println();

    unsigned long timeout = millis();
    while (!client.available() && millis() - timeout < 2000) {
      delay(10);
    }

    while (client.available()) {
      String line = client.readStringUntil('\n');
      if (line.startsWith("TEMP:")) {
        int tempIndex = line.indexOf(':') + 1;
        int humIndex = line.indexOf(',');
        temperature = line.substring(tempIndex, humIndex).toFloat();
        humidity = line.substring(line.indexOf("HUM:") + 4).toFloat();
        return true;
      }
    }
    client.stop();
  }
  return false;
}

unsigned long getNtpTime() {
  IPAddress timeServerIP;
  WiFi.hostByName(ntpServer, timeServerIP);

  memset(packetBuffer, 0, NTP_PACKET_SIZE);
  packetBuffer[0] = 0b11100011;

  udp.begin(2390);
  udp.beginPacket(timeServerIP, 123);
  udp.write(packetBuffer, NTP_PACKET_SIZE);
  udp.endPacket();

  delay(1000);
  if (udp.parsePacket()) {
    udp.read(packetBuffer, NTP_PACKET_SIZE);
    unsigned long high = word(packetBuffer[40], packetBuffer[41]);
    unsigned long low  = word(packetBuffer[42], packetBuffer[43]);
    unsigned long secsSince1900 = high << 16 | low;
    return secsSince1900 - 2208988800UL;
  }

  return 0;
}


// Pins connections
// | TFT Pin     | Connect to Arduino R4 WiFi                        |
// | ----------- | ------------------------------------------------- |
// | **VCC**     | 3.3V (or 5V if rated)                             |
// | **GND**     | GND                                               |
// | **SCK**     | D13                                               |
// | **SDA**     | D11                                               |
// | **CS**      | D10                                               |
// | **AO / DC** | D9                                                |
// | **RESET**   | D8                                                |
// | **LED**     | 3.3V (or to PWM pin if brightness control needed) |

