// Step 1: joystick dot test. Move one dot around the 32x8 matrix with the joystick.
// Used to check which way the joystick axes and the matrix rows/columns point.
//
//   Matrix (MAX7219 x4)  DIN 11, CS 10, CLK 13, 5V  (mounted input side right -> rotated 180°)
//   Joystick KY-023      VRx A0, VRy A1, SW 2 (to GND when pressed), +5V
//   Passive buzzer       + via 220R from pin 9
#include <Arduino.h>
#include <SPI.h>
#include <MD_MAX72xx.h>

const uint8_t W = 32, H = 8;               // field size: x 0..31 left->right, y 0..7 top->bottom
const uint8_t CS_PIN = 10, BUZZER_PIN = 9, SW_PIN = 2;
const uint8_t JOY_X = A0, JOY_Y = A1;

// Calibration switches: change these if the test shows the wrong direction.
const bool FLIP_COL = false;               // matrix: x=0 must be on the LEFT
const bool FLIP_ROW = true;                // matrix: y=0 must be at the TOP
const bool SWAP_XY = false;                // joystick: VRx moves up/down instead of left/right
const bool INVERT_X = false;               // joystick: right gives x-1 instead of x+1
const bool INVERT_Y = false;               // joystick: up gives y+1 instead of y-1

MD_MAX72XX mx(MD_MAX72XX::FC16_HW, CS_PIN, 4);

// Light or clear one dot in our own coordinates (x from the left, y from the top).
void dot(uint8_t x, uint8_t y, bool on) {
  uint8_t col = FLIP_COL ? (W - 1 - x) : x;
  uint8_t row = FLIP_ROW ? (H - 1 - y) : y;
  mx.setPoint(row, col, on);
}

// Joystick -> step of -1, 0 or +1 per axis. 512 is the centre, a dead zone ignores small wobble.
int8_t axis(int raw) {
  if (raw < 300) return -1;
  if (raw > 724) return +1;
  return 0;
}

uint8_t x = W / 2, y = H / 2;
unsigned long lastMove = 0;

void setup() {
  Serial.begin(115200);
  pinMode(SW_PIN, INPUT_PULLUP);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 1);
  mx.clear();
  delay(1000);                             // 1 s dark = clear start marker
  for (int i = 0; i < 3; i++) {            // blink the TOP-LEFT corner 3 times
    dot(0, 0, true);  delay(250);
    dot(0, 0, false); delay(250);
  }
  tone(BUZZER_PIN, 1000, 150);
  dot(x, y, true);
  Serial.println(F("joystick test: x y rawX rawY"));
}

void loop() {
  int rawX = analogRead(JOY_X), rawY = analogRead(JOY_Y);
  int8_t dx = axis(SWAP_XY ? rawY : rawX);
  int8_t dy = axis(SWAP_XY ? rawX : rawY);
  if (INVERT_X) dx = -dx;
  if (INVERT_Y) dy = -dy;

  if (digitalRead(SW_PIN) == LOW) {        // stick pressed: beep and jump back to the centre
    tone(BUZZER_PIN, 2000, 60);
    dot(x, y, false);
    x = W / 2; y = H / 2;
    dot(x, y, true);
    delay(250);                            // crude debounce
  }

  if ((dx || dy) && millis() - lastMove >= 120) {   // move at most once per 120 ms
    lastMove = millis();
    dot(x, y, false);
    x = (x + dx + W) % W;                  // wrap around the edges
    y = (y + dy + H) % H;
    dot(x, y, true);
    tone(BUZZER_PIN, 3000, 5);             // tiny tick per step
  }

  static unsigned long lastPrint = 0;      // Serial log 5 times a second
  if (millis() - lastPrint >= 200) {
    lastPrint = millis();
    Serial.print(x); Serial.print(' '); Serial.print(y); Serial.print(' ');
    Serial.print(rawX); Serial.print(' '); Serial.println(rawY);
  }
}
