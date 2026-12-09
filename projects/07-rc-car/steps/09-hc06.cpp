// Step 9: HC-06 Bluetooth on the Uno (the car's Nano later uses the same pins and code).
// Phone -> HC-06 -> D10: every byte is decoded and printed to the Serial Monitor.
// Serial Monitor -> D11 -> divider -> HC-06 -> phone: type a line, it shows up on the phone.
// The "Bluetooth RC Controller" app sends one letter many times a second while a button is held:
//   F B L R = forward/back/left/right, G I H J = diagonals, S = stop (nothing pressed),
//   0..9 and q = speed 0..100 %. The built-in LED (D13) is on while any move command is active.
#include <Arduino.h>
#include <SoftwareSerial.h>

const int BT_RX = 10;                 // Uno receives on D10  <- HC-06 TXD (3.3 V, fine for the Uno)
const int BT_TX = 11;                 // Uno sends on D11     -> divider -> HC-06 RXD (needs 3.3 V)
const int LED = LED_BUILTIN;          // D13

SoftwareSerial bt(BT_RX, BT_TX);      // a UART made in software: pins 0/1 are taken by USB
char lastCmd = 0;                     // print only when the command changes, not 20 times a second
String typed;

const __FlashStringHelper* meaning(char c) {
  switch (c) {
    case 'F': return F("forward");
    case 'B': return F("back");
    case 'L': return F("left");
    case 'R': return F("right");
    case 'G': return F("forward-left");
    case 'I': return F("forward-right");
    case 'H': return F("back-left");
    case 'J': return F("back-right");
    case 'S': return F("stop");
    default:  return nullptr;
  }
}

void setup() {
  Serial.begin(115200);               // USB to the computer
  bt.begin(9600);                     // HC-06 factory speed
  pinMode(LED, OUTPUT);
  Serial.println(F("=== HC-06 test: connect from the phone, press buttons or type text ==="));
}

void loop() {
  // Phone -> Uno
  while (bt.available()) {
    char c = bt.read();
    if (c == '\r' || c == '\n') continue;
    if (c == lastCmd) continue;       // same letter again: the app repeats it while the button is held
    lastCmd = c;

    if (meaning(c)) {
      digitalWrite(LED, c == 'S' ? LOW : HIGH);
      Serial.print(F("cmd ")); Serial.print(c); Serial.print(F(" = ")); Serial.println(meaning(c));
      bt.print(F("ok ")); bt.println(c);   // answer back: proves D11 -> divider -> RXD works too
    } else if (c >= '0' && c <= '9') {
      Serial.print(F("speed ")); Serial.print((c - '0') * 10); Serial.println(F(" %"));
    } else if (c == 'q') {
      Serial.println(F("speed 100 %"));
    } else {
      Serial.print(F("char '")); Serial.print(c); Serial.println(F("'"));   // text from a terminal app
      lastCmd = 0;                    // typed text may repeat letters: do not filter it
    }
  }

  // Serial Monitor -> phone, line by line
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (typed.length() > 0) { bt.println(typed); Serial.print(F("sent: ")); Serial.println(typed); }
      typed = "";
    } else if (typed.length() < 60) {
      typed += c;
    }
  }
}
