// Step 1: the first program on the ESP32-C6.
// The board has one addressable RGB LED (a WS2812, the same kind as on the strip) on GPIO8.
// We cycle it red -> green -> blue -> off and print what we do, plus a few facts about the chip.
#include <Arduino.h>

const int RGB_PIN = 8;                 // onboard RGB LED (also a boot strapping pin: nothing else on it)
const uint8_t BRIGHT = 40;             // 0..255; 40 is plenty for a LED you look at from 50 cm

struct Color { const char* name; uint8_t r, g, b; };
const Color COLORS[] = {
  {"red",   BRIGHT, 0, 0},
  {"green", 0, BRIGHT, 0},
  {"blue",  0, 0, BRIGHT},
  {"off",   0, 0, 0},
};

void setup() {
  Serial.begin(115200);
  delay(500);                          // give the USB-UART chip a moment, or the first lines get lost
  Serial.println("=== ESP32-C6 blink ===");
  Serial.printf("chip: %s rev %d, %d core(s), %lu MHz\n",
                ESP.getChipModel(), ESP.getChipRevision(), ESP.getChipCores(), ESP.getCpuFreqMHz());
  Serial.printf("flash: %lu KB, free RAM: %lu KB\n", ESP.getFlashChipSize() / 1024, ESP.getFreeHeap() / 1024);
}

void loop() {
  for (const Color& c : COLORS) {
    rgbLedWrite(RGB_PIN, c.r, c.g, c.b);   // core 3.x helper: sends one WS2812 frame using the RMT peripheral
    Serial.printf("%lu ms: %s\n", millis(), c.name);
    delay(700);
  }
}
