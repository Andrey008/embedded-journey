// Step 4: quick run of four simple sensors. One sketch prints all of them;
// connect one sensor at a time and watch its own line in Teleplot.
//   hall / hall_a  Hall module (A0 D0 GND VCC) -> D0 to pin 4 (0 = magnet near), A0 to A2 (field strength)
//   limit  YL-99 limit switch     -> pin 5  (0/1 = lever pressed/released)
//   rain_a / rain_d  rain module  -> A0 / pin 8
//   water  water level sensor     -> A1, powered from pin 9 only while measuring
#include <Arduino.h>

const int HALL_PIN = 4;
const int LIMIT_PIN = 5;
const int RAIN_D_PIN = 8;
const int WATER_PWR_PIN = 9;
const int RAIN_A_PIN = A0;
const int WATER_PIN = A1;
const int HALL_A_PIN = A2;
const unsigned long PERIOD_MS = 100;    // 10 readings per second

void setup() {
  Serial.begin(115200);
  pinMode(HALL_PIN, INPUT_PULLUP);      // module's comparator output; internal pull-up is harmless
  pinMode(LIMIT_PIN, INPUT_PULLUP);     // harmless if the module has its own pull-up
  pinMode(RAIN_D_PIN, INPUT_PULLUP);
  pinMode(WATER_PWR_PIN, OUTPUT);
  digitalWrite(WATER_PWR_PIN, LOW);     // water sensor off between readings: less corrosion
  delay(1000);                          // clear start marker
  Serial.println(F("=== Step 4 start: hall, limit, rain, water ==="));
}

int readWater() {
  digitalWrite(WATER_PWR_PIN, HIGH);    // power on
  delay(10);                            // let the voltage settle
  int v = analogRead(WATER_PIN);        // 0..1023, more water -> higher
  digitalWrite(WATER_PWR_PIN, LOW);     // power off
  return v;
}

void loop() {
  Serial.print(F(">hall:"));   Serial.println(digitalRead(HALL_PIN));
  Serial.print(F(">hall_a:")); Serial.println(analogRead(HALL_A_PIN));  // ~512 no field, one pole up, other down
  Serial.print(F(">limit:"));  Serial.println(digitalRead(LIMIT_PIN));
  Serial.print(F(">rain_a:")); Serial.println(analogRead(RAIN_A_PIN));   // dry ~1023, wet -> lower
  Serial.print(F(">rain_d:")); Serial.println(digitalRead(RAIN_D_PIN));
  Serial.print(F(">water:"));  Serial.println(readWater());
  delay(PERIOD_MS);
}
