// Step 10: step 8 + an HC-SR04 on the nose. Driving forward with an obstacle closer than stopCm -> the drive
// stops at once and "forward" is refused until the way is clear (the car rolls a bit further on its own). Back and steering always work.
// Distance goes to the Serial Monitor / Teleplot as ">dist:NN" 5 times a second.
//
// (step 8 notes) The car's two motors on an MX1508, driven by letters from the phone (HC-05) or the Serial Monitor.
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
// Demo for the video (one person cannot drive and film): D from the app's DEMO button (or "D" in the monitor)
// -> 6 s to start the camera -> a fixed ~9 s routine -> stop. See DEMO[] below.
// Runs on the Uno with the Prototype Shield in the car (the Nano was dropped: no mini-USB cable).
#include <Arduino.h>
#include <SoftwareSerial.h>

// The motors are soldered to the MX1508 the other way round (steering on MOTOR-A, drive on MOTOR-B),
// and the shield's socket wires D5/D6/D9/D3 are not in the planned order either. Fixed here instead of
// re-soldering; directions checked on the car with the shield.
const int DRIVE_FWD = 6;
const int DRIVE_REV = 5;
const int STEER_L = 9;
const int STEER_R = 3;
const int LED = LED_BUILTIN;

int maxDrive = 150;                   // 150/255 of 9 V = ~5.3 V average, the toy motor's home range
int steerPwm = 150;                   // lowest that holds the wheels at the stop: 0.11 A, slip clutch spinning
const unsigned long RAMP_EVERY_MS = 10;
const int RAMP_STEP = 5;              // 5 per 10 ms -> 0..150 in 0.3 s

const int TRIG = 7;                   // HC-SR04 Trig
const int ECHO = 8;                   // HC-SR04 Echo
int stopCm = 15;                      // closer than this: no driving forward (d<cm> in the monitor)
const unsigned long PING_EVERY_MS = 60;   // HC-SR04: not more often, or we hear the previous echo
const unsigned long ECHO_TIMEOUT_US = 12000;  // ~2 m: farther = "nothing there" (and pulseIn blocks less)

int distCm = 999;                     // last distance, 999 = nothing in range
bool blocked = false;                 // obstacle ahead: forward refused

SoftwareSerial bt(10, 11);            // RX = D10 <- HC-05 TXD, TX = D11 -> divider -> HC-05 RXD

int driveTarget = 0;                  // -maxDrive..maxDrive, minus = back
int driveNow = 0;                     // what the motor gets now: walks towards driveTarget
int steerDir = 0;                     // -1 left, 0 straight, 1 right
String typed;

// The demo routine: drive (1 forward, -1 back), steer (-1 left, 1 right), how long in ms.
// While it runs the phone is ignored (the app sends X when you switch to the camera), only D aborts.
// The obstacle stop still works; the last move goes straight until it stops at an obstacle (or 1 s passes).
struct Move { int drive; int steer; unsigned int ms; };
const Move DEMO[] = {
  { 1,  0,  700}, { 0,  0, 500}, {-1,  0,  700}, { 0,  0, 500},    // forward, back
  { 1, -1,  900}, { 0,  0, 500}, {-1, -1,  900}, { 0,  0, 500},    // forward-left, back-left
  { 1,  1,  900}, { 0,  0, 500}, {-1,  1,  900}, { 0,  0, 800},    // forward-right, back-right
  { 1,  0, 1000},                                                  // straight into the obstacle stop
  // ~9 s in all, fits a ~1 x 1.5 m spot. The phone app counts the same times: keep them in step.
};
const int DEMO_STEPS = sizeof(DEMO) / sizeof(DEMO[0]);
const unsigned long DEMO_DELAY_MS = 6000;   // time to switch the phone to the camera
bool demoOn = false;
unsigned long demoT0 = 0;
int demoStep = -1;

int measureCm() {                     // one ping; 999 if no echo within ECHO_TIMEOUT_US
  digitalWrite(TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH); delayMicroseconds(10);    // 10 us pulse = "shout"
  digitalWrite(TRIG, LOW);
  unsigned long us = pulseIn(ECHO, HIGH, ECHO_TIMEOUT_US);   // how long the echo took, there and back
  if (us == 0) return 999;
  return us / 58;                     // sound: 29 us per cm, there and back = 58 us per cm
}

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

void setMotion(int drive, int steer) {
  driveTarget = drive * maxDrive;
  if (steer != steerDir) { steerDir = steer; applySteer(0); }
}

void stopDemo(const __FlashStringHelper* why) {
  demoOn = false;
  nHeld = 0;
  setMotion(0, 0);
  Serial.println(why);
}

void runDemo(unsigned long now) {
  unsigned long t = now - demoT0;
  if (t < DEMO_DELAY_MS) { setMotion(0, 0); return; }    // countdown: stand still
  t -= DEMO_DELAY_MS;
  int i = 0;
  while (i < DEMO_STEPS && t >= DEMO[i].ms) { t -= DEMO[i].ms; i++; }
  if (i >= DEMO_STEPS) { stopDemo(F("demo: done")); return; }
  if (i == DEMO_STEPS - 1 && blocked) { stopDemo(F("demo: done (obstacle)")); return; }
  if (i != demoStep) { demoStep = i; Serial.print(F("demo: move ")); Serial.println(i + 1); }
  setMotion(DEMO[i].drive, DEMO[i].steer);
}

void command(char c) {
  if (demoOn) {                                // the routine drives, the phone is ignored
    if (c == 'D') stopDemo(F("demo: aborted"));
    return;
  }
  if (c == 'D') {
    nHeld = 0;
    setMotion(0, 0);
    demoOn = true;
    demoT0 = millis();
    demoStep = -1;
    Serial.println(F("demo: starts in 6 s"));
    return;
  }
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
    case 'd': stopCm = v; break;
    default: return;
  }
  Serial.print(F("max drive ")); Serial.print(maxDrive);
  Serial.print(F(", steering ")); Serial.print(steerPwm);
  Serial.print(F(", stop at ")); Serial.print(stopCm); Serial.println(F(" cm"));
}

void setup() {
  Serial.begin(115200);
  bt.begin(9600);
  pinMode(LED, OUTPUT);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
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

  if (demoOn) runDemo(now);

  // Obstacle: ping every 60 ms. Two close readings in a row = real (one can be a stray echo).
  static unsigned long lastPing = 0, lastReport = 0;
  static int closeCount = 0;
  if (now - lastPing >= PING_EVERY_MS) {
    lastPing = now;
    distCm = measureCm();
    closeCount = distCm < stopCm ? closeCount + 1 : 0;
    bool wasBlocked = blocked;
    blocked = closeCount >= 2;
    if (blocked && !wasBlocked) Serial.println(F("obstacle: stop"));
  }
  if (blocked && driveTarget > 0) {   // going forward into it: stop NOW, no ramp
    driveTarget = 0;
    driveNow = 0;
    applyDrive(0);
  }
  if (now - lastReport >= 200) {
    lastReport = now;
    Serial.print(F(">dist:")); Serial.print(distCm == 999 ? 0 : distCm); Serial.println(F("§cm"));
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

  bool countdown = demoOn && now - demoT0 < DEMO_DELAY_MS;
  digitalWrite(LED, countdown ? (now / 100) % 2 : (driveNow != 0 || steerDir != 0));   // fast blink = demo soon
}
