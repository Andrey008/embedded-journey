// Step 5b: check the data path with a multimeter.
// GPIO2 is switched HIGH for 3 s, then LOW for 3 s, forever, slow enough for a multimeter to follow.
// Expected: A1 (TXS input) 3.3V / 0V, B1 (TXS output) and the strip side of the 330 ohm resistor 5V / 0V.
// Unplug the wire from the strip's DIN first: a steady level is not valid WS2812 data.
#include <Arduino.h>

const int DATA_PIN = 2;

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("=== DIN check: GPIO2 3 s HIGH / 3 s LOW ===");
  pinMode(DATA_PIN, OUTPUT);
}

void loop() {
  digitalWrite(DATA_PIN, HIGH);
  Serial.println("HIGH: expect A1 = 3.3V, B1 = 5V");
  delay(3000);
  digitalWrite(DATA_PIN, LOW);
  Serial.println("LOW:  expect 0V everywhere");
  delay(3000);
}
