// ESP32 — MPU6050 (or other) example: print pitch,roll,yaw as CSV
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <math.h>

Adafruit_MPU6050 mpu;

unsigned long lastTime = 0;
float pitch = 0, roll = 0, yaw = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial) delay(10);

  if (!mpu.begin()) {
    Serial.println("ERR_NO_MPU6050");
    while (1) delay(10);
  }
  // Optional tuning
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  lastTime = millis();
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  unsigned long now = millis();
  float dt = (now - lastTime) / 1000.0f;
  if (dt <= 0) dt = 0.01;
  lastTime = now;

  // Simple complementary-ish calculation to produce angles in degrees
  // (Replace with your preferred algorithm if you have one)
  float accelX = a.acceleration.x;
  float accelY = a.acceleration.y;
  float accelZ = a.acceleration.z;

  float accelPitch = atan2(accelY, sqrt(accelX*accelX + accelZ*accelZ)) * 180.0 / PI;
  float accelRoll  = atan2(-accelX, accelZ) * 180.0 / PI;

  // integrate gyro (deg/s)
  pitch += g.gyro.x * dt * 180.0 / PI;
  roll  += g.gyro.y * dt * 180.0 / PI;
  yaw   += g.gyro.z * dt * 180.0 / PI;

  // fuse with accel for pitch & roll
  const float alpha = 0.98;
  pitch = alpha * pitch + (1 - alpha) * accelPitch;
  roll  = alpha * roll  + (1 - alpha) * accelRoll;
  // yaw left purely integrated (will drift), use magnetometer for absolute yaw

  // Print CSV line (no extra text)
  Serial.print(pitch, 2); Serial.print(",");
  Serial.print(roll, 2);  Serial.print(",");
  Serial.println(yaw, 2);

  delay(50); // ~20 Hz
}
