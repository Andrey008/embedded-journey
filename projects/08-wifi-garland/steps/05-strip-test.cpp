// Step 5: first light on the strip, behind a TXS0108E level shifter (GPIO2 3.3V -> B1 5V -> 330 ohm -> DIN).
// Three modes, the BOOT button (GPIO9) steps through them:
//   0. All LEDs dim white: is every LED alive?
//   1. Count the LEDs: every 10th LED is red, every 50th blue, so N = marks * 10 + the LEDs after the last mark.
//   2. Check the current limit: the whole strip white at full brightness, but FastLED scales it down to 800 mA.
#include <Arduino.h>
#include <FastLED.h>

const int DATA_PIN = 2;                // to TXS0108E A1
const int BUTTON_PIN = 9;                // BOOT button on the board: LOW when pressed (pull-up on the board)
const int NUM_LEDS = 148;              // counted with the marks in mode 1 (30 LED/m, ~4.9 m)
const int LIMIT_MA = 800;              // bench PSU is limited to 1 A, stay below it

CRGB leds[NUM_LEDS];                   // one RGB value per LED, in RAM; FastLED.show() sends it out
int mode = 0;                          // 0 = all dim, 1 = counting marks, 2 = white with the current limit

void showAllDim() {
  fill_solid(leds, NUM_LEDS, CRGB(10, 10, 10));      // ~4% of full: ~2.4 mA per LED, easy on the PSU
  FastLED.show();
  Serial.println("mode 0: all LEDs dim white. Any dark or wrong-coloured LED = a problem there");
}

void showCountMarks() {
  FastLED.clear();                     // all black
  for (int i = 0; i < NUM_LEDS; i++) {
    int n = i + 1;                     // humans count from 1
    if (n % 50 == 0)      leds[i] = CRGB(0, 0, 60);   // 50th, 100th, 150th: blue
    else if (n % 10 == 0) leds[i] = CRGB(60, 0, 0);   // 10th, 20th, ...: red
  }
  leds[0] = CRGB(0, 60, 0);            // the very first LED green: shows where the data enters
  FastLED.show();
  Serial.println("mode 1: count marks. red = every 10th, blue = every 50th, first LED green");
}

void showWhiteLimited() {
  fill_solid(leds, NUM_LEDS, CRGB::White);           // ask for full white everywhere...
  // ...and let FastLED work out how far to dim it so the strip stays under LIMIT_MA.
  uint8_t b = calculate_max_brightness_for_power_mW(leds, NUM_LEDS, 255, 5 * LIMIT_MA);
  FastLED.show();
  Serial.printf("mode 2: white, power limit %d mA -> brightness %d/255. Check the PSU current\n", LIMIT_MA, b);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("=== strip test ===");
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds, NUM_LEDS);   // WS2812B wants the bytes in G-R-B order
  FastLED.setMaxPowerInVoltsAndMilliamps(5, LIMIT_MA);       // every show() is scaled to fit this budget

  // Clear start marker: first 10 LEDs red for 2 s, then the real test begins.
  FastLED.clear();
  fill_solid(leds, 10, CRGB(60, 0, 0));
  FastLED.show();
  Serial.println("start marker: first 10 LEDs red");
  delay(2000);

  showAllDim();
}

void loop() {
  static bool wasPressed = false;
  bool pressed = digitalRead(BUTTON_PIN) == LOW;
  if (pressed && !wasPressed) {        // react only at the moment of pressing, not while held
    mode = (mode + 1) % 3;             // 0 -> 1 -> 2 -> 0
    if (mode == 0) showAllDim();
    else if (mode == 1) showCountMarks();
    else showWhiteLimited();
    delay(50);                         // crude debounce: ignore contact bounce for 50 ms
  }
  wasPressed = pressed;

  // Resend the frame 5 times a second. A strip that was powered up after the ESP started
  // stays dark (it got nothing), so without this you would need to press RST every time.
  static unsigned long lastShow = 0;
  if (millis() - lastShow > 200) {
    lastShow = millis();
    FastLED.show();
  }
}
