#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

Adafruit_MPU6050 mpu;

// Pick ESP32-C6 I2C pins
#define SDA_PIN 4
#define SCL_PIN 5

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Start I2C with custom pins
  Wire.begin(SDA_PIN, SCL_PIN);

  // Initialize MPU6050
  if (!mpu.begin()) {
    Serial.println("Failed to find MPU6050 chip. Check wiring!");
    while (1) { delay(10); }
  }

  Serial.println("MPU6050 ready!");

  // Configure ranges
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);     // ±8g
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);          // ±500°/s
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);       // Low-pass filter
}

void loop() {
  sensors_event_t accel, gyro, temp;
  mpu.getEvent(&accel, &gyro, &temp);

  // --- Acceleration ---
  Serial.print("Accel (m/s^2) X: ");
  Serial.print(accel.acceleration.x);
  Serial.print(" Y: ");
  Serial.print(accel.acceleration.y);
  Serial.print(" Z: ");
  Serial.println(accel.acceleration.z);

  // --- Gyroscope ---
  Serial.print("Gyro (deg/s)   X: ");
  Serial.print(gyro.gyro.x);
  Serial.print(" Y: ");
  Serial.print(gyro.gyro.y);
  Serial.print(" Z: ");
  Serial.println(gyro.gyro.z);

  // --- Temperature ---
  Serial.print("Temp (C): ");
  Serial.println(temp.temperature);

  Serial.println("-------------------------");
  delay(500);
}
