// Step 1: HC-SR04 ultrasonic range finder.
// Trig on pin 7 starts a "shout", Echo on pin 6 stays HIGH while the sound flies there and back.
// Echo length in microseconds / 58 = distance in cm.
#include <Arduino.h>

const int TRIG_PIN = 7;
const int ECHO_PIN = 6;
const unsigned long TIMEOUT_US = 30000;  // wait max 30 ms (~5 m); no echo -> pulseIn() returns 0
const unsigned long PERIOD_MS = 60;      // datasheet minimum cycle: 60 ms (~16 measurements/s)

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);
  delay(1000);                           // clear start marker: 1 s of silence after reset
  Serial.println(F("=== HC-SR04 start: echo_us -> cm ==="));
}

void loop() {
  // 1. Trigger: a clean 10 us HIGH pulse on Trig
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // 2. Measure how long Echo stays HIGH
  unsigned long echoUs = pulseIn(ECHO_PIN, HIGH, TIMEOUT_US);

  // 3. Print
  if (echoUs == 0) {
    Serial.println(F("no echo (too far or soft surface)"));
  } else {
    float cm = echoUs / 58.0;            // speed of sound 343 m/s, there and back
    Serial.print(F(">echo_us:"));        // Teleplot lines start with '>'
    Serial.println(echoUs);
    Serial.print(F(">cm:"));
    Serial.println(cm, 1);
  }

  delay(PERIOD_MS);
}
