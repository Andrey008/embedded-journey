// Step 7: RFID-RC522 over SPI through a TXS0108E level shifter. Prints the UID of every tag.
//   Uno 10 (SS)  -> B1 -> A1 -> RC522 SDA
//   Uno 13 (SCK) -> B2 -> A2 -> RC522 SCK
//   Uno 11 (MOSI)-> B3 -> A3 -> RC522 MOSI
//   Uno 12 (MISO)<- B4 <- A4 <- RC522 MISO
//   Uno 9  (RST) -> B5 -> A5 -> RC522 RST
//   RC522 3.3V -> Uno 3.3V (NEVER 5V), TXS0108E: VA = 3.3V, VB = 5V, OE tied to VA
#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>

const uint8_t SS_PIN = 10, RST_PIN = 9;
MFRC522 rfid(SS_PIN, RST_PIN);

void setup() {
  Serial.begin(115200);
  delay(1000);                                   // 1 s pause = clear start marker
  SPI.begin();
  rfid.PCD_Init();

  // First check that SPI works at all: the chip has a version register.
  // 0x91 or 0x92 = genuine MFRC522, 0x88/0x12 = clones. 0x00 or 0xFF = no answer: check wiring / OE / power.
  byte v = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  Serial.print(F("RC522 version: 0x")); Serial.println(v, HEX);
  if (v == 0x00 || v == 0xFF) Serial.println(F("!! no answer over SPI"));
  Serial.println(F("bring a card, keyfob or sticker"));
}

void loop() {
  if (!rfid.PICC_IsNewCardPresent()) return;     // nothing near the antenna
  if (!rfid.PICC_ReadCardSerial()) return;       // something there, but reading failed: try again

  Serial.print(F("UID:"));
  for (byte i = 0; i < rfid.uid.size; i++) {     // UID is 4 bytes on most tags (7 on some stickers)
    Serial.print(rfid.uid.uidByte[i] < 0x10 ? " 0" : " ");
    Serial.print(rfid.uid.uidByte[i], HEX);
  }
  MFRC522::PICC_Type type = rfid.PICC_GetType(rfid.uid.sak);
  Serial.print(F("  type: ")); Serial.println(rfid.PICC_GetTypeName(type));

  rfid.PICC_HaltA();                             // put the tag to sleep so it isn't read 100 times a second
}
