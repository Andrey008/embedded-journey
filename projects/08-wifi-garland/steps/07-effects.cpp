// Step 7: three effects on the strip, switched by the BOOT button.
//   0. rainbow  - colours flow along the strip
//   1. comet    - one bright dot running along with a fading tail
//   2. twinkle  - random stars light up and slowly fade out
// Everything runs on millis(): loop() never waits, so later the web server (step 8) can run alongside.
#include <Arduino.h>
#include <FastLED.h>

const int DATA_PIN = 2;
const int BUTTON_PIN = 9;              // BOOT button, LOW when pressed
const int NUM_LEDS = 148;
const int LIMIT_MA = 800;              // bench PSU limited to 1 A; FastLED's model is pessimistic, real draw is ~55% of this
const uint8_t BRIGHTNESS = 128;        // global brightness 0..255, the power limit can lower it further

CRGB leds[NUM_LEDS];
int effect = 0;
const char* NAMES[] = {"rainbow", "comet", "twinkle"};

// --- effects: each one draws ONE frame and returns immediately ---

void rainbow() {
  static uint8_t hue = 0;              // static: keeps its value between calls, like a variable outside the function
  fill_rainbow(leds, NUM_LEDS, hue, 3);   // start colour = hue, each next LED +3 on the colour wheel (0..255)
  hue++;                               // shift the start colour a little every frame: the rainbow flows
}

void comet() {
  static int pos = 0;
  static uint8_t hue = 0;
  fadeToBlackBy(leds, NUM_LEDS, 40);   // dim every LED by 40/256 (~15%): what was lit before becomes the tail
  leds[pos] = CHSV(hue, 255, 255);     // HSV: hue, saturation, value. Easier for effects than RGB
  pos++;
  if (pos >= NUM_LEDS) {               // ran off the end: start again with the next colour
    pos = 0;
    hue += 40;
  }
}

void twinkle() {
  fadeToBlackBy(leds, NUM_LEDS, 8);    // slow fade: the stars die out over ~1 s
  if (random8() < 80) {                // in ~30% of frames a new star appears (random8() gives 0..255)
    leds[random16(NUM_LEDS)] = CHSV(random8(), 180, 255);   // random LED, random colour, a bit pastel
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("=== effects: BOOT = next effect ===");
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, LIMIT_MA);
  FastLED.setBrightness(BRIGHTNESS);
  Serial.printf("effect: %s\n", NAMES[effect]);
}

void loop() {
  // 1. Button: switch effect at the moment of pressing.
  static bool wasPressed = false;
  static unsigned long lastPress = 0;
  bool pressed = digitalRead(BUTTON_PIN) == LOW;
  if (pressed && !wasPressed && millis() - lastPress > 200) {   // 200 ms debounce without delay()
    lastPress = millis();
    effect = (effect + 1) % 3;
    FastLED.clear();                   // start the new effect from a dark strip
    Serial.printf("effect: %s\n", NAMES[effect]);
  }
  wasPressed = pressed;

  // 2. Animation: a new frame every 20 ms (50 frames per second).
  static unsigned long lastFrame = 0;
  if (millis() - lastFrame >= 20) {
    lastFrame = millis();
    if (effect == 0) rainbow();
    else if (effect == 1) comet();
    else twinkle();
    FastLED.show();                    // send the frame: ~4.4 ms for 148 LEDs
  }
}
