// Step 8: MAX7219 LED matrix 4x (8x8), scrolling text.
//   Matrix input side: VCC -> 5V, GND -> GND, DIN -> 11 (MOSI), CS -> 10, CLK -> 13 (SCK)
#include <Arduino.h>
#include <SPI.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>

// FC16_HW is the common blue 4-in-1 module. If letters are mirrored or upside down,
// try MD_MAX72XX::GENERIC_HW or MD_MAX72XX::PAROLA_HW.
const MD_MAX72XX::moduleType_t HW = MD_MAX72XX::FC16_HW;
const uint8_t DEVICES = 4;                 // four 8x8 blocks in a chain
const uint8_t CS_PIN = 10;                 // DIN and CLK are the hardware SPI pins 11 and 13

MD_Parola matrix(HW, CS_PIN, DEVICES);

void setup() {
  Serial.begin(115200);
  matrix.begin();
  // My matrix lies with its input pins on the right, so everything is rotated 180°:
  // flip up-down + left-right turns it back. FLIP_LR mirrors the scroll too, so we scroll RIGHT.
  matrix.setZoneEffect(0, true, PA_FLIP_UD);
  matrix.setZoneEffect(0, true, PA_FLIP_LR);
  matrix.setIntensity(1);                  // 0..15; keep low: all dots on full draw >1 A
  matrix.displayClear();
  delay(1000);                             // 1 s dark = clear start marker
  Serial.println(F("matrix test start"));
  // text, alignment, speed (ms per step, lower = faster), pause at the end (ms), effect in, effect out
  matrix.displayText("HELLO W03", PA_CENTER, 50, 1000, PA_SCROLL_RIGHT, PA_SCROLL_RIGHT);  // RIGHT: mirrored by FLIP_LR, looks like normal right-to-left
}

void loop() {
  if (matrix.displayAnimate()) {           // true when one full pass has finished
    Serial.println(F("pass done"));
    matrix.displayReset();                 // start the same text again
  }
}
