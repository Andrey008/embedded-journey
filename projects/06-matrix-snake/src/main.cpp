// Snake on a 32x8 LED matrix, steered with a joystick.
//   Press the stick to start / pause. Eat the blinking dot to grow and speed up.
//   Edges wrap around; biting yourself ends the game and shows the score.
//
//   Matrix (MAX7219 x4)  DIN 11, CS 10, CLK 13, 5V  (mounted input side right -> rotated 180°)
//   Joystick KY-023      VRx A0, VRy A1, SW 2 (to GND when pressed), +5V
//   Passive buzzer       + via 220R from pin 9
#include <Arduino.h>
#include <SPI.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>

const uint8_t W = 32, H = 8;               // field: x 0..31 left->right, y 0..7 top->bottom
const uint8_t CS_PIN = 10, BUZZER_PIN = 9, SW_PIN = 2;
const uint8_t JOY_X = A0, JOY_Y = A1;
const bool FLIP_COL = false, FLIP_ROW = true;   // calibrated in step 1

const uint16_t START_MS = 220;             // step time at the start (lower = faster)
const uint16_t MIN_MS = 90;                // fastest speed
const uint8_t SPEEDUP_MS = 6;              // faster by this much per eaten food
const uint8_t START_LEN = 5;

MD_Parola text(MD_MAX72XX::FC16_HW, CS_PIN, 4);   // for words and the score
MD_MAX72XX *mx;                                   // same matrix, raw pixels for the game

// ---- snake storage ----
// A cell is stored as one byte: x + y * 32 (0..255). The body is a ring buffer:
// head moves forward in the array, the tail follows; nothing is ever shifted.
uint8_t body[W * H];
uint16_t headIdx, len;
uint8_t occupied[W];                       // one byte per column, bit y = snake is there
uint8_t food;
int8_t dx, dy, nextDx, nextDy;             // current direction and the one asked by the stick
uint16_t stepMs;
unsigned long lastStep, lastBlink;
bool foodOn;

enum Mode { M_TITLE, M_PLAY, M_PAUSE, M_OVER };
Mode mode;

uint8_t cellX(uint8_t c) { return c % W; }
uint8_t cellY(uint8_t c) { return c / W; }
uint8_t cell(uint8_t x, uint8_t y) { return x + y * W; }
bool isSnake(uint8_t c) { return occupied[cellX(c)] & (1 << cellY(c)); }

void dot(uint8_t c, bool on) {
  uint8_t col = FLIP_COL ? (W - 1 - cellX(c)) : cellX(c);
  uint8_t row = FLIP_ROW ? (H - 1 - cellY(c)) : cellY(c);
  mx->setPoint(row, col, on);
}

void mark(uint8_t c, bool on) {            // update the occupancy map and the screen together
  if (on) occupied[cellX(c)] |= (1 << cellY(c));
  else    occupied[cellX(c)] &= ~(1 << cellY(c));
  dot(c, on);
}

void showText(const char *s) {             // static centered text, rotated like the game
  mx->clear();
  text.displayText(s, PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
  while (!text.displayAnimate()) {}
}

bool buttonPressed() {                     // true once per press (waits for release)
  if (digitalRead(SW_PIN) == HIGH) return false;
  delay(20);                               // debounce
  while (digitalRead(SW_PIN) == LOW) {}
  return true;
}

void placeFood() {
  do { food = random(W * H); } while (isSnake(food));
  foodOn = true;
  dot(food, true);
}

void newGame() {
  mx->clear();
  memset(occupied, 0, sizeof(occupied));
  len = START_LEN;
  for (uint8_t i = 0; i < len; i++) {      // horizontal snake in the middle, head on the right
    body[i] = cell(W / 2 - START_LEN + 1 + i, H / 2);
    mark(body[i], true);
  }
  headIdx = len - 1;
  dx = nextDx = 1; dy = nextDy = 0;
  stepMs = START_MS;
  placeFood();
  lastStep = lastBlink = millis();
  mode = M_PLAY;
  tone(BUZZER_PIN, 1000, 80);
  Serial.println(F("new game"));
}

void readStick() {
  int rx = analogRead(JOY_X), ry = analogRead(JOY_Y);
  int8_t sx = rx < 300 ? -1 : rx > 724 ? 1 : 0;
  int8_t sy = ry < 300 ? -1 : ry > 724 ? 1 : 0;
  if (sx && sx != -dx && dy != 0) { nextDx = sx; nextDy = 0; }   // turn only, never reverse
  if (sy && sy != -dy && dx != 0) { nextDy = sy; nextDx = 0; }
}

void gameOver() {
  uint16_t score = len - START_LEN;
  Serial.print(F("game over, score ")); Serial.println(score);
  for (int i = 0; i < 3; i++) {            // blink the whole snake 3 times
    for (uint16_t k = 0; k < len; k++) dot(body[(headIdx + W * H - k) % (W * H)], false);
    delay(200);
    for (uint16_t k = 0; k < len; k++) dot(body[(headIdx + W * H - k) % (W * H)], true);
    delay(200);
  }
  tone(BUZZER_PIN, 400, 200); delay(220);  // falling "you lost" tune
  tone(BUZZER_PIN, 300, 200); delay(220);
  tone(BUZZER_PIN, 200, 500); delay(600);
  static char buf[8];
  snprintf(buf, sizeof(buf), "%u", score);
  showText(buf);
  mode = M_OVER;
}

void step() {
  dx = nextDx; dy = nextDy;
  uint8_t head = body[headIdx];
  uint8_t nx = (cellX(head) + dx + W) % W;           // wrap around the edges
  uint8_t ny = (cellY(head) + dy + H) % H;
  uint8_t next = cell(nx, ny);
  bool eat = (next == food);

  if (!eat) {                                        // tail leaves first, so chasing it is allowed
    uint8_t tail = body[(headIdx + W * H - (len - 1)) % (W * H)];
    mark(tail, false);
  }
  if (isSnake(next)) { gameOver(); return; }

  headIdx = (headIdx + 1) % (W * H);
  body[headIdx] = next;
  mark(next, true);

  if (eat) {
    len++;
    if (stepMs > MIN_MS + SPEEDUP_MS) stepMs -= SPEEDUP_MS;
    tone(BUZZER_PIN, 1800, 40);
    if (len == W * H) { showText("WIN!"); mode = M_OVER; return; }
    placeFood();
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(SW_PIN, INPUT_PULLUP);
  text.begin();
  text.setZoneEffect(0, true, PA_FLIP_UD);           // matrix lies rotated 180°
  text.setZoneEffect(0, true, PA_FLIP_LR);
  text.setIntensity(1);
  mx = text.getGraphicObject();
  mx->clear();
  delay(1000);                                       // 1 s dark = clear start marker
  showText("SNAKE");
  mode = M_TITLE;
  Serial.println(F("snake ready, press the stick"));
}

void loop() {
  unsigned long now = millis();
  switch (mode) {
    case M_TITLE:
    case M_OVER:
      if (buttonPressed()) {
        randomSeed(micros());                        // press time is random enough
        newGame();
      }
      break;

    case M_PLAY:
      if (buttonPressed()) { mode = M_PAUSE; tone(BUZZER_PIN, 600, 60); break; }
      readStick();
      if (now - lastBlink >= 150) {                  // blinking food is easy to spot
        lastBlink = now;
        foodOn = !foodOn;
        dot(food, foodOn);
      }
      if (now - lastStep >= stepMs) { lastStep = now; step(); }
      break;

    case M_PAUSE:
      if (buttonPressed()) { mode = M_PLAY; lastStep = millis(); tone(BUZZER_PIN, 1000, 60); }
      break;
  }
}
