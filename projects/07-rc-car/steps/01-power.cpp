// Step 1: separate motor power + common ground.
// No motor code yet: this sketch only proves the Uno is alive and the port works.
// The actual check is with the multimeter (see the step 1 wiring table).
#include <Arduino.h>

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.println(F("W04 step 1: Uno alive. Check rails with the multimeter."));
}

void loop() {
  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));  // blink = sketch is running
  delay(500);
}
