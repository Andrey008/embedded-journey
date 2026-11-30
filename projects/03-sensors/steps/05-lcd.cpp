// Step 5: LCD 1602A in parallel 4-bit mode.
// 6 signal wires: RS (command or text), E (strobe "take it now"), D4..D7 (data, half a byte at a time).
#include <Arduino.h>
#include <LiquidCrystal.h>

//                RS  E  D4 D5 D6 D7
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

void setup() {
  Serial.begin(115200);
  lcd.begin(16, 2);                 // 16 columns, 2 rows
  lcd.print("Hello, W03!");         // row 0, starts at column 0
  delay(1000);
  Serial.println(F("=== LCD 1602 start ==="));
}

void loop() {
  lcd.setCursor(0, 1);              // column 0, row 1 (second line)
  lcd.print("uptime ");
  lcd.print(millis() / 1000);       // seconds since reset
  lcd.print(" s   ");               // trailing spaces erase leftovers
  delay(200);
}
