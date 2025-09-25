#include <SPI.h>
#include <MFRC522.h>

#define RST_PIN         9          // Reset pin
#define SS_PIN          10         // Slave select (SDA)

MFRC522 mfrc522(SS_PIN, RST_PIN);  // Create MFRC522 instance

void setup() {
  Serial.begin(9600);         // Initialize serial communication
  while (!Serial);            // Wait for Serial to be ready (for Leonardo/Micro)

  SPI.begin();                // Init SPI bus
  mfrc522.PCD_Init();         // Init MFRC522 module
  Serial.println("Place your RFID card near the reader...");
}

void loop() {
  // Check for new card
  if (!mfrc522.PICC_IsNewCardPresent()) {
    return;
  }

  // Check if card can be read
  if (!mfrc522.PICC_ReadCardSerial()) {
    Serial.println("Failed to read card.");
    return;
  }

  // Print UID
  Serial.print("Card UID: ");
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    Serial.prin
t(mfrc522.uid.uidByte[i] < 0x10 ? " 0" : " ");
    Serial.print(mfrc522.uid.uidByte[i], HEX);
  }
  Serial.println();

  // Print card type
  MFRC522::PICC_Type piccType = mfrc522.PICC_GetType(mfrc522.uid.sak);
  Serial.print("Card Type: ");
  Serial.println(mfrc522.PICC_GetTypeName(piccType));

  // Halt card to stop communication
  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
}


// Ports Connections
// | MFRC522 Pin | Arduino Pin | Description                     |
// | ----------- | ----------- | ------------------------------- |
// | VCC         | 3.3V        |  Vin                            |
// | GND         | GND         | Ground                          |
// | RST         | D9          | Reset pin                       |
// | SDA (SS)    | D10         | Slave Select                    |
// | MOSI        | D11         | SPI MOSI                        |
// | MISO        | D12         | SPI MISO                        |
// | SCK         | D13         | SPI Clock                       |
