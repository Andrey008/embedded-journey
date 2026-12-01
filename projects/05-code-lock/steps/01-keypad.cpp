// Step 1: keypad test. Shows the last pressed key on the LCD and in Serial.
//
//   LCD 1602 (4-bit)  RS 12, E 11, D4..D7 -> 5, 4, 3, 2, backlight always on (220R to 5V)
//   Keypad 4x4        rows R1..R4 -> A0..A3, columns C1..C4 -> 6..9
#include <Arduino.h>
#include <LiquidCrystal.h>
#include <Keypad.h>

LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

const byte ROWS = 4, COLS = 4;
const char KEYS[ROWS][COLS] = {            // what is printed on the keypad
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'},
};
byte rowPins[ROWS] = {A0, A1, A2, A3};     // connector sockets 1..4
byte colPins[COLS] = {6, 7, 8, 9};         // connector sockets 5..8
Keypad keypad(makeKeymap(KEYS), rowPins, colPins, ROWS, COLS);

void setup() {
  Serial.begin(115200);
  lcd.begin(16, 2);
  lcd.print(F("Keypad test"));
  lcd.setCursor(0, 1);
  lcd.print(F("Press a key..."));
  Serial.println(F("keypad test ready"));
}

void loop() {
  char key = keypad.getKey();              // scans the rows; returns 0 if nothing new was pressed
  if (!key) return;
  Serial.print(F("key: "));
  Serial.println(key);
  lcd.setCursor(0, 1);
  lcd.print(F("Key: "));
  lcd.print(key);
  lcd.print(F("          "));              // wipe leftovers of "Press a key..."
}
