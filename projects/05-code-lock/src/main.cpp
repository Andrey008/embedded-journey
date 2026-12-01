// Code lock: type the PIN on a 4x4 keypad, '#' to enter, '*' to clear.
// Right PIN -> relay clicks for 3 s + high double beep.
// Wrong PIN -> long low tone. Three wrong in a row -> keypad locked for 30 s.
//
//   LCD 1602 (4-bit)  RS 12, E 11, D4..D7 -> 5, 4, 3, 2, backlight always on (220R to 5V)
//   Keypad 4x4        rows R1..R4 -> A0..A3, columns C1..C4 -> 6..9
//   Passive buzzer    + via 220R from pin 13, - to GND
//   Relay module      S -> pin 10, + -> 5V, - -> GND (HIGH = relay on)
#include <Arduino.h>
#include <LiquidCrystal.h>
#include <Keypad.h>

const char PIN_CODE[] = "1234";
const unsigned long OPEN_MS = 3000;        // how long the relay stays on
const unsigned long LOCKOUT_MS = 30000;    // penalty after MAX_ERRORS wrong tries
const int MAX_ERRORS = 3;
const int MAX_LEN = 8;                     // longest PIN we accept on screen

const int BUZZER_PIN = 13;
const int RELAY_PIN = 10;

LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

const byte ROWS = 4, COLS = 4;
const char KEYS[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'},
};
byte rowPins[ROWS] = {A0, A1, A2, A3};
byte colPins[COLS] = {6, 7, 8, 9};
Keypad keypad(makeKeymap(KEYS), rowPins, colPins, ROWS, COLS);

// S_ prefix: Keypad.h already #defines OPEN and CLOSED
enum State { S_ENTER, S_OPEN, S_LOCKED };  // what the lock is doing right now
State state = S_ENTER;
unsigned long stateSince = 0;              // millis() when we entered the current state
char typed[MAX_LEN + 1] = "";              // digits typed so far (+1 for the '\0' terminator)
int len = 0;
int errors = 0;
int lastShownSec = -1;                     // to redraw the lockout countdown once per second

void showEnter() {
  lcd.clear();
  lcd.print(F("Enter PIN:"));
  lcd.setCursor(0, 1);
  for (int i = 0; i < len; i++) lcd.print('*');   // never show the real digits
}

void goTo(State s) {
  state = s;
  stateSince = millis();
  lastShownSec = -1;
}

void openLock() {
  Serial.println(F("PIN ok -> open"));
  errors = 0;
  digitalWrite(RELAY_PIN, HIGH);           // relay coil on: click, COM connects to NO
  lcd.clear();
  lcd.print(F("Access granted"));
  lcd.setCursor(0, 1);
  lcd.print(F("OPEN"));
  tone(BUZZER_PIN, 2000, 80);
  delay(120);                              // short pause between the two beeps
  tone(BUZZER_PIN, 2500, 80);
  goTo(S_OPEN);
}

void wrongPin() {
  errors++;
  Serial.print(F("wrong PIN, errors: "));
  Serial.println(errors);
  tone(BUZZER_PIN, 200, 700);              // long low tone
  lcd.clear();
  lcd.print(F("Wrong PIN"));
  lcd.setCursor(0, 1);
  lcd.print(F("Tries left: "));
  lcd.print(MAX_ERRORS - errors);
  delay(1200);                             // let the user read it
  if (errors >= MAX_ERRORS) {
    Serial.println(F("locked for 30 s"));
    goTo(S_LOCKED);
  } else {
    showEnter();
  }
}

void handleKey(char key) {
  tone(BUZZER_PIN, 2000, 30);              // key click
  if (key == '*') {                        // clear
    len = 0;
  } else if (key == '#') {                 // enter
    typed[len] = '\0';
    bool ok = strcmp(typed, PIN_CODE) == 0;
    len = 0;
    if (ok) { openLock(); return; }
    wrongPin();
    return;
  } else if (key >= '0' && key <= '9' && len < MAX_LEN) {
    typed[len++] = key;                    // letters A..D are ignored
  }
  showEnter();
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);            // relay off at start
  lcd.begin(16, 2);
  tone(BUZZER_PIN, 1000, 150);
  Serial.println(F("code lock ready"));
  showEnter();
}

void loop() {
  unsigned long now = millis();
  char key = keypad.getKey();

  switch (state) {
    case S_ENTER:
      if (key) handleKey(key);
      break;

    case S_OPEN:                             // keys are ignored while open
      if (now - stateSince >= OPEN_MS) {
        digitalWrite(RELAY_PIN, LOW);      // relay off: click back
        Serial.println(F("closed"));
        goTo(S_ENTER);
        showEnter();
      }
      break;

    case S_LOCKED: {                         // keys are ignored, show countdown
      unsigned long left = (LOCKOUT_MS - (now - stateSince) + 999) / 1000;
      if (now - stateSince >= LOCKOUT_MS) {
        errors = 0;
        goTo(S_ENTER);
        showEnter();
      } else if ((int)left != lastShownSec) {
        lastShownSec = left;
        lcd.clear();
        lcd.print(F("LOCKED"));
        lcd.setCursor(0, 1);
        lcd.print(F("Wait "));
        lcd.print(left);
        lcd.print(F(" s"));
      }
      break;
    }
  }
}
