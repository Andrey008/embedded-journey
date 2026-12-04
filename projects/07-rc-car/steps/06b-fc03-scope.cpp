// Step 6b: look at the raw FC-03 signal in Teleplot.
// Every 2 ms: the D0 state (0/1) with its own timestamp, so Teleplot draws it like a slow scope.
// Every 0.5 s: pulses counted by the interrupt and rpm.
// Type a PWM value (0..255) in the monitor and press Enter to change the motor speed.
#include <Arduino.h>

const int FWD_PIN = 5;                // IBT_2 RPWM
const int REV_PIN = 6;                // IBT_2 LPWM, kept at 0
const int SENSOR_PIN = 2;             // FC-03 D0 (interrupt pin)
const int NOTCHES = 8;
const unsigned long SAMPLE_MS = 2;    // raw signal: 500 points per second
const unsigned long WINDOW_MS = 500;  // rpm window

volatile unsigned long pulses = 0;
volatile unsigned long lastPulseUs = 0;
int pwm = 30;                         // start speed
String typed;

void onPulse() {
  if (digitalRead(SENSOR_PIN) != LOW) return;   // skip short noise spikes
  unsigned long now = micros();
  if (now - lastPulseUs > 300) {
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
  Serial.println(F("=== FC-03 raw view. Type PWM 0..255 + Enter ==="));
  analogWrite(FWD_PIN, pwm);
}

void loop() {
  static unsigned long lastSample = 0, lastWindow = 0;
  unsigned long now = millis();

  // 1) raw sensor state, with timestamp: ">d0:<ms>:<value>"
  if (now - lastSample >= SAMPLE_MS) {
    lastSample = now;
    Serial.print(F(">d0:"));
    Serial.print(now);
    Serial.print(':');
    Serial.println(digitalRead(SENSOR_PIN));
  }

  // 2) pulses and rpm every 0.5 s
  if (now - lastWindow >= WINDOW_MS) {
    lastWindow = now;
    noInterrupts();
    unsigned long n = pulses;
    pulses = 0;
    interrupts();
    Serial.print(F(">pulses:"));
    Serial.println(n);
    Serial.print(F(">rpm:"));
    Serial.println(n * (60000UL / WINDOW_MS) / NOTCHES);
    Serial.print(F(">pwm:"));
    Serial.println(pwm);
  }

  // 3) new PWM from the monitor
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (typed.length() > 0) {
        pwm = constrain(typed.toInt(), 0, 255);
        typed = "";
        analogWrite(FWD_PIN, pwm);
      }
    } else if (isDigit(c)) {
      typed += c;
    }
  }
}
