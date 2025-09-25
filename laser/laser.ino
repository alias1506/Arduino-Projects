#define LASER_PIN 9  // Connect the SIG pin to Digital Pin 9

void setup() {
  pinMode(LASER_PIN, OUTPUT);
}

void loop() {
  digitalWrite(LASER_PIN, HIGH);  // Turn laser ON
  delay(1000);                    // Wait for 1 second
  digitalWrite(LASER_PIN, LOW);   // Turn laser OFF
  delay(1000);                    // Wait for 1 second
}
