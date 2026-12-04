// Step 5: how much current does a relay coil take?
// Relay module: S -> pin 10, + -> 5V (through the multimeter in mA mode), - -> GND.
// The relay switches on for 4 s, off for 4 s: enough time to read the multimeter.
#include <Arduino.h>

const int RELAY_PIN = 10;
const unsigned long HOLD_MS = 4000;

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);       // relay off
  delay(3000);                        // clear start marker
  Serial.println(F("=== Relay current test ==="));
}

void loop() {
  digitalWrite(RELAY_PIN, HIGH);      // transistor on the module opens, coil gets 5 V: click
  Serial.println(F("RELAY ON  -> read mA now"));
  delay(HOLD_MS);
  digitalWrite(RELAY_PIN, LOW);       // coil off, the diode on the module eats the voltage spike
  Serial.println(F("RELAY OFF -> should be ~0-3 mA"));
  delay(HOLD_MS);
}
