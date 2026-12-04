// Step 3: DC motor through one channel of the MX1508 (IN1/IN2 -> MOTOR-A).
// IN1 = PWM, IN2 = 0  -> forward
// IN1 = 0,   IN2 = PWM -> backward
// both 0              -> coast (motor spins down by itself)
// PWM 0..255 = how much of the time the driver is "on" = speed.
#include <Arduino.h>

const int IN1_PIN = 5;            // hardware PWM pin (Timer0, ~980 Hz)
const int IN2_PIN = 6;            // hardware PWM pin (Timer0, ~980 Hz)
const int PWM_STEP = 15;          // ramp in steps of 15: 0, 15, 30 ... MAX_PWM
const int MAX_PWM = 45;          // top speed of the ramp (255 = full)
const unsigned long STEP_MS = 3000;  // 3 s on each speed: time to read the PSU current
const unsigned long PAUSE_MS = 1500; // stop between directions (driver must not flip instantly)

void stopMotor() {
  analogWrite(IN1_PIN, 0);
  analogWrite(IN2_PIN, 0);
}

// Ramp one direction from 0 to MAX_PWM. pwmPin gets the PWM, the other pin stays at 0.
void ramp(int pwmPin, int zeroPin, const __FlashStringHelper* name) {
  analogWrite(zeroPin, 0);
  for (int pwm = 0; pwm <= MAX_PWM; pwm += PWM_STEP) {
    analogWrite(pwmPin, pwm);
    Serial.print(name);
    Serial.print(F(" pwm "));
    Serial.println(pwm);
    delay(STEP_MS);
  }
  delay(1000);                    // 1 s at top speed
}

void setup() {
  Serial.begin(115200);
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);
  stopMotor();
  delay(3000);                    // clear start marker: 3 s of standing still
  Serial.println(F("=== DC motor start ==="));
}

void loop() {
  ramp(IN1_PIN, IN2_PIN, F("FORWARD"));
  stopMotor();
  Serial.println(F("STOP"));
  delay(PAUSE_MS);

  ramp(IN2_PIN, IN1_PIN, F("BACKWARD"));
  stopMotor();
  Serial.println(F("STOP"));
  delay(PAUSE_MS);
}
