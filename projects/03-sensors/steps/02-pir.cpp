// Step 2: HC-SR501 PIR motion sensor.
// OUT on pin 2 goes HIGH when warm moving body is seen, and stays HIGH for Tx time.
// The sketch mirrors OUT on the built-in LED and measures how long each HIGH lasts,
// so you can calibrate the Tx knob with numbers instead of a stopwatch.
#include <Arduino.h>

const int PIR_PIN = 2;
const unsigned long WARMUP_MS = 60000;   // datasheet: ~1 min after power-up the output is unreliable

int lastState = LOW;
unsigned long highSince = 0;             // millis() when OUT went HIGH

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT);               // PIR drives the line itself (3.3V HIGH, Uno reads it as 1)
  pinMode(LED_BUILTIN, OUTPUT);
  delay(1000);                           // clear start marker
  Serial.println(F("=== HC-SR501 start: warming up 60 s, don't move ==="));
}

void loop() {
  unsigned long now = millis();
  int state = digitalRead(PIR_PIN);
  digitalWrite(LED_BUILTIN, state);      // LED L = what the sensor says right now

  if (state != lastState) {              // print only on change, not every loop
    Serial.print(now / 1000.0, 1);
    Serial.print(F(" s  "));
    if (state == HIGH) {
      highSince = now;
      Serial.println(F("motion"));
    } else {
      Serial.print(F("clear, was HIGH for "));
      Serial.print((now - highSince) / 1000.0, 1);
      Serial.println(F(" s"));
    }
    if (now < WARMUP_MS) Serial.println(F("  (still warming up, ignore)"));
    lastState = state;
  }

  static unsigned long lastPlot = 0;     // Teleplot: 10 points per second
  if (now - lastPlot >= 100) {
    lastPlot = now;
    Serial.print(F(">pir:"));
    Serial.println(state);
  }
}
