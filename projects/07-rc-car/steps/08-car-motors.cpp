// Step 8: the car's two motors on an MX1508, driven by letters from the phone (HC-05) or the Serial Monitor.
//   F / B = drive forward / back, L / R = steer left / right, G I H J = diagonals,
//   S = a button was released, X = stop everything.
// Tuning from the Serial Monitor (one per line):  m<0..255> = max drive PWM, h<0..255> = steering PWM.
//
// Drive motor 0.4 Ohm (step 7): stalled it wants 3-5 A, the MX1508 gives ~2.5 A peak -> ramp up slowly,
// cap the PWM. Free-running at PWM 150 / 9 V it takes 0.5 A.
// Steering: the plan was a short full "kick" and a low "hold", because a stalled 1.9 Ohm motor would take
// ~2.4 A. On the car it turned out the steering gearbox has a slip clutch: at the stop the motor keeps
// spinning (buzzes) and only 0.11 A flows at PWM 150, while PWM 70-110 cannot hold against the centering
// spring. So steering simply gets one constant PWM.
// Same pins as the Nano in the car, so this code moves over unchanged.
#include <Arduino.h>
#include <SoftwareSerial.h>

// The motors are soldered to the MX1508 the other way round: steering on MOTOR-A, drive on MOTOR-B.
// Swapped here instead of re-soldering (directions checked on the car).
const int DRIVE_FWD = 3;              // MX1508 IN4 (motor B = drive)
const int DRIVE_REV = 9;              // MX1508 IN3
const int STEER_L = 5;                // MX1508 IN1 (motor A = steering)
const int STEER_R = 6;                // MX1508 IN2
const int LED = LED_BUILTIN;

int maxDrive = 150;                   // 150/255 of 9 V = ~5.3 V average, the toy motor's home range
int steerPwm = 150;                   // lowest that holds the wheels at the stop: 0.11 A, slip clutch spinning
const unsigned long RAMP_EVERY_MS = 10;
const int RAMP_STEP = 5;              // 5 per 10 ms -> 0..150 in 0.3 s

SoftwareSerial bt(10, 11);            // RX = D10 <- HC-05 TXD, TX = D11 -> divider -> HC-05 RXD

int driveTarget = 0;                  // -maxDrive..maxDrive, minus = back
int driveNow = 0;                     // what the motor gets now: walks towards driveTarget
int steerDir = 0;                     // -1 left, 0 straight, 1 right
String typed;

void applyDrive(int v) {              // v < 0 = back
  analogWrite(DRIVE_FWD, v > 0 ? v : 0);
  analogWrite(DRIVE_REV, v < 0 ? -v : 0);
}

void applySteer(int pwm) {            // both 0 = motor free, the rack's spring centers the wheels
  analogWrite(STEER_L, steerDir < 0 ? pwm : 0);
  analogWrite(STEER_R, steerDir > 0 ? pwm : 0);
}

// The phone app sends a letter when a button is pressed (F B L R) and "S" when ANY button is released,
// so "S" does not say which one. We remember the held buttons in the order they were pressed and treat
// "S" as "the last pressed one was released": hold F, add L, let go of L -> the car keeps driving.
// (Release the first button first and the guess is wrong until the second release: then all stops.)
// Diagonal letters G I H J (other apps) = two buttons at once. Lowercase f b l r (apps where the release
// text can be set, e.g. Bluetooth Electronics) = exactly this button was released: no guessing at all.
char held[2];                         // at most one drive button + one steering button
int nHeld = 0;

void forget(char a, char b) {         // drop a or b from the list (the other direction of the same motor)
  int k = 0;
  for (int i = 0; i < nHeld; i++) if (held[i] != a && held[i] != b) held[k++] = held[i];
  nHeld = k;
}

void press(char c) {
  if (c == 'F' || c == 'B') forget('F', 'B'); else forget('L', 'R');
  held[nHeld++] = c;
}

void applyHeld() {
  int drive = 0, steer = 0;
  for (int i = 0; i < nHeld; i++) {
    if (held[i] == 'F') drive = 1;
    if (held[i] == 'B') drive = -1;
    if (held[i] == 'L') steer = -1;
    if (held[i] == 'R') steer = 1;
  }
  driveTarget = drive * maxDrive;
  if (steer != steerDir) { steerDir = steer; applySteer(0); }   // switch the old direction off first
}

void command(char c) {
  switch (c) {
    case 'F': case 'B': case 'L': case 'R': press(c); break;
    case 'G': nHeld = 0; press('F'); press('L'); break;
    case 'I': nHeld = 0; press('F'); press('R'); break;
    case 'H': nHeld = 0; press('B'); press('L'); break;
    case 'J': nHeld = 0; press('B'); press('R'); break;
    case 'S': if (nHeld > 0) nHeld--; break;   // the last pressed button was released
    case 'f': forget('F', 'F'); break;         // apps that say WHICH button was released:
    case 'b': forget('B', 'B'); break;         // lowercase = this one is let go
    case 'l': forget('L', 'L'); break;
    case 'r': forget('R', 'R'); break;
    case 'X': nHeld = 0; break;                // X = stop everything (from the monitor)
    default:                                   // unknown: show it, so we can learn what the app sends
      if (c >= 32 && c < 127) { Serial.print(F("char '")); Serial.print(c); Serial.println('\''); }
      return;
  }
  applyHeld();
  Serial.print(F("cmd ")); Serial.print(c); Serial.print(F("  held: "));
  for (int i = 0; i < nHeld; i++) Serial.print(held[i]);
  Serial.println();
}

void tune(String s) {                 // m150 / h150 from the Serial Monitor
  s.trim();
  if (s.length() < 2) { if (s.length() == 1) command(toupper(s[0])); return; }
  int v = constrain(s.substring(1).toInt(), 0, 255);
  switch (tolower(s[0])) {
    case 'm': maxDrive = v; break;
    case 'h': steerPwm = v; break;
    default: return;
  }
  Serial.print(F("max drive ")); Serial.print(maxDrive);
  Serial.print(F(", steering ")); Serial.println(steerPwm);
}

void setup() {
  Serial.begin(115200);
  bt.begin(9600);
  pinMode(LED, OUTPUT);
  applyDrive(0);
  applySteer(0);
  Serial.println(F("=== car motors: F B L R S from the phone or here; m/h<0..255> to tune ==="));
  tune("m" + String(maxDrive));       // print the current settings
}

void loop() {
  unsigned long now = millis();

  while (bt.available()) command(bt.read());
  while (Serial.available()) {        // the monitor: lines, so "h60" arrives as one piece
    char c = Serial.read();
    if (c == '\n' || c == '\r') { if (typed.length()) tune(typed); typed = ""; }
    else if (typed.length() < 10) typed += c;
  }

  // Drive: step towards the target, never jump (start current) and pass through 0 on reversing.
  static unsigned long lastRamp = 0;
  if (now - lastRamp >= RAMP_EVERY_MS) {
    lastRamp = now;
    if (driveNow < driveTarget) driveNow = min(driveNow + RAMP_STEP, driveTarget);
    else if (driveNow > driveTarget) driveNow = max(driveNow - RAMP_STEP, driveTarget);
    applyDrive(driveNow);
  }

  // Steering: constant PWM while a turn is held (S switches it off).
  if (steerDir != 0) applySteer(steerPwm);

  digitalWrite(LED, driveNow != 0 || steerDir != 0);
}
