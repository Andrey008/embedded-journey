// Step 2: SG90 servo on pin 9, powered from the bench supply (bottom rails, 5 V).
// The servo wants one pulse every 20 ms; the pulse width sets the angle:
// ~0.5 ms = 0 deg, ~1.5 ms = 90 deg, ~2.4 ms = 180 deg.
#include <Arduino.h>
#include <Servo.h>            // arduino-libraries/Servo; uses Timer1, so PWM on pins 9/10 is off

const int SERVO_PIN = 9;
const int ANGLES[] = {0, 90, 180, 90};   // one round of the test
const unsigned long HOLD_MS = 2000;      // stay on each angle for 2 s (enough to read the scope)

Servo servo;

void setup() {
  Serial.begin(115200);
  delay(3000);                           // clear start marker: 3 s with no pulses at all
  servo.attach(SERVO_PIN);               // from here the library sends a pulse every 20 ms
  Serial.println(F("=== SG90 start: angle -> pulse width ==="));
}

void loop() {
  for (int angle : ANGLES) {
    servo.write(angle);                  // library turns the angle into a pulse width
    Serial.print(F("angle "));
    Serial.print(angle);
    Serial.print(F(" deg -> pulse "));
    Serial.print(servo.readMicroseconds());  // the width it actually sends, in microseconds
    Serial.println(F(" us"));
    delay(HOLD_MS);
  }
}
