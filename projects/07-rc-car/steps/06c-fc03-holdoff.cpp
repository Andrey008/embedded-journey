// Step 6c: FC-03 rpm counter that survives an "interrupt storm".
// Problem: the LM393 on the FC-03 has no hysteresis. While a notch edge crosses the beam,
// its output can chatter at hundreds of kHz (worse with motor noise). Every chatter edge fires
// the interrupt, the Uno spends all its time inside it and the main loop freezes.
// Fix: after a counted pulse, switch the interrupt OFF and switch it back ON only when the
// pin has been HIGH and quiet for QUIET_US. The chatter is ignored, real notches still count.
// Teleplot 2: "power" (0..100 %) and "rpm" (0..7000) get a min/max, so they show as gauges.
#include <Arduino.h>

const int FWD_PIN = 5;                // IBT_2 RPWM
const int REV_PIN = 6;                // IBT_2 LPWM, kept at 0
const int SENSOR_PIN = 2;             // FC-03 D0 -> 10k -> D2 (INT0)
const int NOTCHES = 1;                // one slot in the disk = one pulse per turn
const int SPEEDS[] = {60, 90, 120, 150, 180, 210, 255};
const int N_SPEEDS = sizeof(SPEEDS) / sizeof(SPEEDS[0]);
const unsigned long HOLD_MS = 4000;   // 4 s on each speed
const unsigned long WINDOW_MS = 500;  // rpm window
const unsigned long QUIET_US = 100;   // pin must stay HIGH this long before we listen again

volatile unsigned long pulses = 0;
volatile bool armed = true;           // false = interrupt is off, waiting for the pin to calm down

void onPulse() {
  EIMSK &= ~(1 << INT0);              // INT0 off: chatter after this edge cannot fire again
  armed = false;
  pulses++;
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

void setup() {
  Serial.begin(115200);
  pinMode(FWD_PIN, OUTPUT);
  pinMode(REV_PIN, OUTPUT);
  analogWrite(REV_PIN, 0);
  analogWrite(FWD_PIN, 0);
  pinMode(SENSOR_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(SENSOR_PIN), onPulse, FALLING);
  delay(3000);                        // clear start marker
  Serial.println(F("=== FC-03 rpm (storm-proof) start ==="));
}

void loop() {
  static int idx = -1;                // which speed we are on
  static unsigned long speedStart = 0, windowStart = 0;
  unsigned long now = millis();

  rearmIfQuiet();                     // must run often: no delay() anywhere in this loop

  // next speed every HOLD_MS; after the last one a 3 s stop (idx == N_SPEEDS), then start again
  unsigned long holdFor = (idx == N_SPEEDS) ? 3000 : HOLD_MS;
  if (idx < 0 || now - speedStart >= holdFor) {
    idx = (idx + 1) % (N_SPEEDS + 1);
    speedStart = now;
    if (idx == N_SPEEDS) {
      analogWrite(FWD_PIN, 0);
      Serial.println(F("STOP"));
    } else {
      analogWrite(FWD_PIN, SPEEDS[idx]);
    }
  }

  // Gauge ranges: sent every 5 s, so Teleplot gets them even if it connects later.
  static unsigned long lastAttr = 0;
  if (lastAttr == 0 || now - lastAttr >= 5000) {
    lastAttr = now;
    Serial.println(F(">ATTR|power|min=0|max=100"));
    Serial.println(F(">ATTR|rpm|min=0|max=7000"));
  }

  // rpm every WINDOW_MS
  if (now - windowStart >= WINDOW_MS) {
    windowStart = now;
    noInterrupts();
    unsigned long n = pulses;
    pulses = 0;
    interrupts();
    int pwm = (idx == N_SPEEDS) ? 0 : SPEEDS[idx];
    Serial.print(F(">power:"));
    Serial.print(pwm * 100L / 255);   // 0..255 -> 0..100 %
    Serial.println(F("§%"));          // unit shown next to the number
    Serial.print(F(">rpm:"));
    Serial.print(n * (60000UL / WINDOW_MS) / NOTCHES);
    Serial.println(F("§rpm"));
  }
}
