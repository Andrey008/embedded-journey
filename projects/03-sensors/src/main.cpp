// Step 7b: RFID lock. Known card -> green LED for 2 s, unknown -> red LED blinks 3 times.
// RC522 wiring is the same as step 7 (SPI through the TXS0108E level shifter), plus:
//   Uno 7 -> 220R -> green LED -> GND   ("door open")
//   Uno 6 -> 220R -> red LED   -> GND   ("access denied")
#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>

const uint8_t SS_PIN = 10, RST_PIN = 9;
const uint8_t GREEN_PIN = 7, RED_PIN = 6;
MFRC522 rfid(SS_PIN, RST_PIN);

// Allowed tags. To add one: bring it, copy the UID printed in the monitor here.
const byte ALLOWED[][4] = {
  {0xDC, 0x59, 0xD3, 0x16},
};
const uint8_t ALLOWED_COUNT = sizeof(ALLOWED) / sizeof(ALLOWED[0]);

bool isAllowed() {
  if (rfid.uid.size != 4) return false;          // 7-byte stickers are never on the list
  for (uint8_t i = 0; i < ALLOWED_COUNT; i++) {
    if (memcmp(rfid.uid.uidByte, ALLOWED[i], 4) == 0) return true;  // all 4 bytes match
  }
  return false;
}

void printUid() {
  Serial.print(F("UID:"));
  for (byte i = 0; i < rfid.uid.size; i++) {
    Serial.print(rfid.uid.uidByte[i] < 0x10 ? " 0" : " ");
    Serial.print(rfid.uid.uidByte[i], HEX);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(RED_PIN, OUTPUT);

  // Start marker: both LEDs on for 1 s, so it's clear on video when the sketch begins.
  digitalWrite(GREEN_PIN, HIGH); digitalWrite(RED_PIN, HIGH);
  delay(1000);
  digitalWrite(GREEN_PIN, LOW);  digitalWrite(RED_PIN, LOW);

  SPI.begin();
  rfid.PCD_Init();
  byte v = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  Serial.print(F("RC522 version: 0x")); Serial.println(v, HEX);
  if (v == 0x00 || v == 0xFF) Serial.println(F("!! no answer over SPI: check OE / power"));
  Serial.println(F("lock ready"));
}

void loop() {
  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  printUid();
  if (isAllowed()) {
    Serial.println(F("  -> OPEN"));
    digitalWrite(GREEN_PIN, HIGH);
    delay(2000);                                 // "door" stays open 2 s
    digitalWrite(GREEN_PIN, LOW);
  } else {
    Serial.println(F("  -> DENIED"));
    for (uint8_t i = 0; i < 3; i++) {            // 3 short red blinks
      digitalWrite(RED_PIN, HIGH); delay(150);
      digitalWrite(RED_PIN, LOW);  delay(150);
    }
  }

  rfid.PICC_HaltA();                             // put the tag to sleep: one touch = one decision
}
