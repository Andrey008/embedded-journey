// Step 9b: what exactly does the phone app send? Prints EVERY byte from the HC-05 with a timestamp,
// no filtering, so we can see what a button sends on press, while held and on release.
#include <Arduino.h>
#include <SoftwareSerial.h>

SoftwareSerial bt(10, 11);            // RX = D10 <- HC-05 TXD, TX = D11 -> divider -> HC-05 RXD

void setup() {
  Serial.begin(115200);
  bt.begin(9600);
  Serial.println(F("=== raw bytes from HC-05: time ms, char, hex ==="));
}

void loop() {
  while (bt.available()) {
    byte b = bt.read();
    Serial.print(millis());
    Serial.print(F(" ms  "));
    if (b >= 32 && b < 127) { Serial.print('\''); Serial.print((char)b); Serial.print('\''); }
    else Serial.print(F("---"));      // not a printable letter (e.g. 0x0A = newline)
    Serial.print(F("  0x"));
    if (b < 16) Serial.print('0');
    Serial.println(b, HEX);
  }
}
