// Step 6: count motor speed with an FC-03 slot sensor and a cardboard disk (8 notches).
// Motor: IBT_2 (RPWM -> D5, LPWM -> D6), forward only here.
// FC-03: D0 -> pin 2. Every notch passing the slot = one pulse = one interrupt.
// Output is in Teleplot format (">name:value"), open Teleplot to see the graphs.
#include <Arduino.h>

const int FWD_PIN = 5;                // PWM forward
const int REV_PIN = 6;                // kept at 0
const int SENSOR_PIN = 2;             // on the Uno only pins 2 and 3 can trigger interrupts
const int NOTCHES = 8;                // pulses per one turn of the disk
const int SPEEDS[] = {60, 90, 120, 150, 180};   // PWM levels to test
const unsigned long HOLD_MS = 4000;   // 4 s on each speed
const unsigned long WINDOW_MS = 500;  // count pulses over 0.5 s, then compute rpm

volatile unsigned long pulses = 0;    // changed inside the interrupt -> must be volatile
volatile unsigned long lastPulseUs = 0;

// Interrupt handler: runs by itself on every falling edge from the sensor. Keep it tiny.
void onPulse() {
  // Motor noise makes very short spikes; a real notch keeps the pin LOW for a long time.
  // By the time we get here (a few microseconds later) a spike is already gone -> skip it.
  if (digitalRead(SENSOR_PIN) != LOW) return;
  unsigned long now = micros();
  if (now - lastPulseUs > 300) {      // ignore edge "chatter" shorter than 0.3 ms
    pulses++;
    lastPulseUs = now;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(FWD_PIN, OUTPUT);
  pinMode(REV_PIN, OUTPUT);
  analogWrite(REV_PIN, 0);
  analogWrite(FWD_PIN, 0);
  pinMode(SENSOR_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(SENSOR_PIN), onPulse, FALLING);
  delay(3000);                        // clear start marker
  Serial.println(F("=== FC-03 rpm test start ==="));
}

void loop() {
  for (int pwm : SPEEDS) {
    analogWrite(FWD_PIN, pwm);
    unsigned long start = millis();
    while (millis() - start < HOLD_MS) {
      noInterrupts();                 // read and reset the counter without the interrupt cutting in
      pulses = 0;
      interrupts();
      delay(WINDOW_MS);
      noInterrupts();
      unsigned long n = pulses;
      interrupts();
      unsigned long rpm = n * (60000UL / WINDOW_MS) / NOTCHES;   // pulses in 0.5 s -> turns per minute
      Serial.print(F(">pwm:"));
      Serial.println(pwm);
      Serial.print(F(">rpm:"));
      Serial.println(rpm);
    }
  }
  analogWrite(FWD_PIN, 0);
  Serial.println(F("STOP"));
  delay(3000);
}
