// Step 4: 28BYJ-48 stepper through the ULN2003 board, half-step mode.
// Type an angle in the Serial Monitor (e.g. 90, 180, 360, -90) and press Enter:
// the shaft turns by that many degrees (minus = the other way).
// Type s and a number (e.g. s1200) to set the max speed in steps per second.
#include <Arduino.h>
#include <AccelStepper.h>

const long STEPS_PER_REV = 4096;  // half-step mode: ~4096 steps per shaft turn (gearbox ~64:1)

// HALF4WIRE = 8-phase half-step sequence over 4 coils.
// Pin order is IN1, IN3, IN2, IN4 (8, 10, 9, 11): that is the coil order this library expects for 28BYJ-48.
AccelStepper stepper(AccelStepper::HALF4WIRE, 8, 10, 9, 11);

bool moving = false;
String typed;                         // characters typed so far, until Enter

void setup() {
  Serial.begin(115200);
  stepper.setMaxSpeed(800);           // steps per second (~12 rpm at the shaft)
  stepper.setAcceleration(400);       // steps per second^2: smooth start and stop
  stepper.disableOutputs();           // coils off until there is a command
  delay(3000);                        // clear start marker
  Serial.println(F("=== Stepper ready. Angle: 90, -360 ... Speed: s1200 (steps/s). Then Enter ==="));
}

void loop() {
  // The PlatformIO monitor sends every key at once, so collect characters until Enter.
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {   // Enter
      if (typed.startsWith("s")) {   // speed command: s1200
        long speed = typed.substring(1).toInt();
        typed = "";
        stepper.setMaxSpeed(speed);
        Serial.print(F("\nmax speed "));
        Serial.print(speed);
        Serial.print(F(" steps/s = "));
        Serial.print(speed * 60.0 / STEPS_PER_REV, 1);   // steps/s -> shaft rpm
        Serial.println(F(" rpm"));
      } else if (typed.length() > 0) {
        long deg = typed.toInt();     // "-90" -> -90
        typed = "";
        Serial.println();
        if (deg != 0) {
          long steps = deg * STEPS_PER_REV / 360;   // degrees -> steps
          stepper.enableOutputs();    // power the coils
          stepper.move(steps);        // relative move from where it is now
          moving = true;
          Serial.print(F("turn "));
          Serial.print(deg);
          Serial.print(F(" deg = "));
          Serial.print(steps);
          Serial.println(F(" steps"));
        }
      }
    } else if (isDigit(c) || c == '-' || c == 's') {
      typed += c;
      Serial.print(c);                // echo, so you see what you type
    }
  }

  stepper.run();                      // makes at most one step per call; must be called very often

  if (moving && stepper.distanceToGo() == 0) {
    stepper.disableOutputs();         // done: coils off, otherwise the motor heats up standing still
    moving = false;
    Serial.print(F("done, position "));
    Serial.print(stepper.currentPosition() * 360 / STEPS_PER_REV);
    Serial.println(F(" deg from start"));
  }
}
