// Step 6e: same as 6d, but controlled over Serial (from tools/dashboard.html or any monitor).
// Commands, one per line:  start  = run the 60..255 sequence,  stop = motor off,
//                          p<0..100> = hold this power in %, e.g. p40.
// Starts in "idle": the motor does not move until a command arrives.
//
// (6d notes) Step 6d: smooth rpm. Same motor test and storm-proof interrupt as 6c, but rpm is measured
// differently.
// 6c counted pulses in a 0.5 s window. With 1 slot in the disk that is 120 rpm per pulse,
// so the value jumped (4800 -> 4920 -> 4800) and arrived only twice a second: the gauge
// moved in steps.
// 6d measures the TIME between pulses with micros() (4 us resolution, at 6600 rpm a turn is
// ~9 ms, so the error is well below 0.1 %), averages all periods of the last 100 ms, sends rpm
// 10 times a second and smooths it with an exponential moving average (EMA).
// Teleplot / dashboard: "power" (0..100 %), "rpm" (smoothed) and "rpm_raw" (before EMA).
#include <Arduino.h>

const int FWD_PIN = 5;                // IBT_2 RPWM
const int REV_PIN = 6;                // IBT_2 LPWM, kept at 0
const int SENSOR_PIN = 2;             // FC-03 D0 -> 10k -> D2 (INT0)
const int NOTCHES = 1;                // one slot in the disk = one pulse per turn
const int SPEEDS[] = {60, 90, 120, 150, 180, 210, 255};
const int N_SPEEDS = sizeof(SPEEDS) / sizeof(SPEEDS[0]);
const unsigned long HOLD_MS = 4000;   // 4 s on each speed
const unsigned long REPORT_MS = 100;  // send rpm 10 times a second
const unsigned long QUIET_US = 100;   // pin must stay HIGH this long before we listen again
const unsigned long STOP_US = 500000; // no pulse for 0.5 s -> the shaft is standing (rpm 0)
const float ALPHA = 0.3;              // EMA: 0.1 = very smooth but slow, 1.0 = no smoothing

volatile bool armed = true;           // false = interrupt is off, waiting for the pin to calm down
volatile unsigned long lastEdgeUs = 0;   // time of the last counted pulse (0 = none yet)
volatile unsigned long periodSumUs = 0;  // sum of periods since the last report
volatile unsigned int periodCount = 0;   // how many periods are in that sum

void onPulse() {
  EIMSK &= ~(1 << INT0);              // INT0 off: chatter after this edge cannot fire again
  armed = false;
  unsigned long t = micros();
  if (lastEdgeUs != 0) {              // the very first pulse has no period yet
    periodSumUs += t - lastEdgeUs;
    periodCount++;
  }
  lastEdgeUs = t;
}

// Called from loop() as often as possible: re-enables the interrupt when the signal is quiet.
void rearmIfQuiet() {
  static unsigned long highSince = 0;
  static bool high = false;
  if (armed) return;
  if (digitalRead(SENSOR_PIN) == HIGH) {
    if (!high) { high = true; highSince = micros(); }
    else if (micros() - highSince >= QUIET_US) {
      EIFR = (1 << INTF0);            // forget edges that happened while we were not listening
      EIMSK |= (1 << INT0);           // INT0 back on
      armed = true;
      high = false;
    }
  } else {
    high = false;                     // still LOW or chattering: start the quiet timer again
  }
}

// rpm from the periods collected since the last call.
float measureRpm() {
  static float last = 0;
  noInterrupts();
  unsigned long sum = periodSumUs, n = periodCount, edge = lastEdgeUs;
  periodSumUs = 0;
  periodCount = 0;
  interrupts();

  if (n > 0) {
    // n periods took sum us -> one turn takes sum / n / NOTCHES us
    last = 60e6 * n / sum / NOTCHES;
    return last;
  }
  // No full period in this report: the motor is slow or stopping.
  unsigned long since = micros() - edge;
  if (edge == 0 || since >= STOP_US) {
    last = 0;
    return 0;
  }
  // The next pulse is late, so the shaft is at most this fast: lets rpm fall smoothly to 0.
  float atMost = 60e6 / since / NOTCHES;
  if (atMost < last) last = atMost;
  return last;
}

enum Mode { IDLE, AUTO, MANUAL };
Mode mode = IDLE;
int pwm = 0;                          // what the motor gets now (0..255)
int idx = -1;                         // AUTO: which speed of SPEEDS we are on
unsigned long speedStart = 0;
String typed;

void setPwm(int value) {
  pwm = constrain(value, 0, 255);
  analogWrite(FWD_PIN, pwm);
}

void reportMode() {
  Serial.print(F(">mode:"));
  Serial.print(mode == IDLE ? F("idle") : mode == AUTO ? F("auto") : F("manual"));
  Serial.println(F("|t"));            // |t = text telemetry in Teleplot
}

void handleCommand(String cmd) {
  cmd.trim();
  cmd.toLowerCase();
  if (cmd == "start") {
    mode = AUTO;
    idx = -1;                         // loop() picks the first speed right away
  } else if (cmd == "stop") {
    mode = IDLE;
    setPwm(0);
  } else if (cmd.startsWith("p")) {   // p40 -> 40 %
    int percent = constrain(cmd.substring(1).toInt(), 0, 100);
    mode = MANUAL;
    setPwm(percent * 255L / 100);
  } else {
    return;                           // unknown command: ignore
  }
  reportMode();
}

void readCommands() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (typed.length() > 0) handleCommand(typed);
      typed = "";
    } else if (typed.length() < 16) {
      typed += c;
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(FWD_PIN, OUTPUT);
  pinMode(REV_PIN, OUTPUT);
  analogWrite(REV_PIN, 0);
  setPwm(0);
  pinMode(SENSOR_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(SENSOR_PIN), onPulse, FALLING);
  Serial.println(F("=== FC-03 remote: send start / stop / p<0..100> ==="));
  reportMode();
}

void loop() {
  static unsigned long lastReport = 0, lastAttr = 0;
  static float smooth = 0;
  unsigned long now = millis();

  rearmIfQuiet();                     // must run often: no delay() anywhere in this loop
  readCommands();

  // AUTO: next speed every HOLD_MS; after the last one a 3 s stop (idx == N_SPEEDS), then again
  if (mode == AUTO) {
    unsigned long holdFor = (idx == N_SPEEDS) ? 3000 : HOLD_MS;
    if (idx < 0 || now - speedStart >= holdFor) {
      idx = (idx + 1) % (N_SPEEDS + 1);
      speedStart = now;
      setPwm(idx == N_SPEEDS ? 0 : SPEEDS[idx]);
    }
  }

  // Gauge ranges and mode: every 5 s, so Teleplot / the dashboard get them even if they connect later.
  if (lastAttr == 0 || now - lastAttr >= 5000) {
    lastAttr = now;
    Serial.println(F(">ATTR|power|min=0|max=100"));
    Serial.println(F(">ATTR|rpm|min=0|max=8000"));
    reportMode();
  }

  // rpm every REPORT_MS
  if (now - lastReport >= REPORT_MS) {
    lastReport = now;
    float raw = measureRpm();
    smooth += (raw - smooth) * ALPHA; // move 30 % of the way to the new value
    if (raw == 0 && smooth < 50) smooth = 0;   // land exactly on 0 when stopped
    Serial.print(F(">power:"));
    Serial.print(pwm * 100L / 255);   // 0..255 -> 0..100 %
    Serial.println(F("§%"));
    Serial.print(F(">rpm:"));
    Serial.print((long)(smooth + 0.5));
    Serial.println(F("§rpm"));
    Serial.print(F(">rpm_raw:"));
    Serial.println((long)(raw + 0.5));
  }
}
