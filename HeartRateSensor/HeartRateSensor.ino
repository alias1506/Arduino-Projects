#include <Wire.h>
#include "MAX30105.h"      // SparkFun MAX3010x library
#include "heartRate.h"     // SparkFun heart rate algorithm

MAX30105 particleSensor;

#define RATE_SIZE 4        // Number of samples for averaging BPM
byte rates[RATE_SIZE];     // Array of heart rates
byte rateSpot = 0;
long lastBeat = 0;         // Time at which the last beat occurred

float beatsPerMinute;
int beatAvg;

// Dynamic thresholding
long fingerThreshold = 2000;   // initial guess, will update at runtime

void setup()
{
  Serial.begin(115200);
  Wire.begin(21, 22); // SDA=21, SCL=22 for ESP32

  if (!particleSensor.begin(Wire, I2C_SPEED_STANDARD)) {
    Serial.println("MAX3010x was not found. Please check wiring/power.");
    while (1);
  }

  Serial.println("Place your finger on the sensor...");

  // --- Sensor configuration ---
  particleSensor.setup();                 // Default settings
  particleSensor.setLEDMode(2);           // 2 = Red + IR (1=Red only, 3=Red+IR+Green)
  particleSensor.setSampleRate(100);      // 100 samples per second
  particleSensor.setPulseWidth(411);      // Wider pulse for better SNR
  particleSensor.setADCRange(4096);       // ADC range in nA

  // LED brightness (0x00 = off, 0xFF = max)
  particleSensor.setPulseAmplitudeRed(0x3F);   // Red LED
  particleSensor.setPulseAmplitudeIR(0x3F);    // IR LED
  particleSensor.setPulseAmplitudeGreen(0x00); // Green LED off
}

void loop()
{
  long irValue = particleSensor.getIR();

  // --- Update threshold dynamically ---
  // If no finger, IR is usually low and stable. Learn baseline.
  static long baseline = 0;
  static int baselineCount = 0;

  if (baselineCount < 100) {  // collect baseline over first 100 samples
    baseline += irValue;
    baselineCount++;
    if (baselineCount == 100) {
      baseline /= 100;
      fingerThreshold = baseline + 2000;  // threshold = baseline + offset
      Serial.print("Calibrated baseline = ");
      Serial.print(baseline);
      Serial.print(" | Finger threshold set to ");
      Serial.println(fingerThreshold);
    }
  }

  // --- Finger detection ---
  if (irValue < fingerThreshold) {
    Serial.print("IR=");
    Serial.print(irValue);
    Serial.println(" -> No finger detected");
    beatAvg = 0;
    delay(200);
    return;
  }

  // --- Heartbeat detection ---
  if (checkForBeat(irValue)) {
    long delta = millis() - lastBeat;
    lastBeat = millis();

    beatsPerMinute = 60 / (delta / 1000.0);

    if (beatsPerMinute < 255 && beatsPerMinute > 20) {
      rates[rateSpot++] = (byte)beatsPerMinute;
      rateSpot %= RATE_SIZE;

      // Calculate average BPM
      beatAvg = 0;
      for (byte x = 0; x < RATE_SIZE; x++)
        beatAvg += rates[x];
      beatAvg /= RATE_SIZE;
    }

    Serial.print("IR=");
    Serial.print(irValue);
    Serial.print("  BPM=");
    Serial.print(beatsPerMinute);
    Serial.print("  Avg BPM=");
    Serial.println(beatAvg);
  }
}

// pin diagram
// | Sensor Pin  | ESP32 Pin                           |
// | ----------- | ----------------------------------- |
// | `VIN`       | `3.3V` (or 5V if board supports it) |
// | `GND`       | `GND`                               |
// | `SDA`       | `GPIO21`                            |
// | `SCL`       | `GPIO22`                            |


