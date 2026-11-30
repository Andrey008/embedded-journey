// Weather station: time + temperature + pressure on an LCD 1602,
// three screens and backlight brightness switched from an IR remote.
//
//   LCD 1602 (4-bit)  RS 12, E 11, D4..D7 -> 5, 4, 3, 2, backlight A via 220R from pin 9 (PWM)
//   DS3231 clock      I2C 0x68 (A4 SDA, A5 SCL), 3.3V
//   BMP280 sensor     I2C 0x76, 3.3V (temperature + pressure, no humidity)
//   KY-022 IR         S -> pin 7
#include <Arduino.h>
#include <EEPROM.h>
#include <LiquidCrystal.h>
#include <RTClib.h>
#include <Adafruit_BMP280.h>
#include <IRremote.hpp>

const int IR_PIN = 7;
const int BACKLIGHT_PIN = 9;               // PWM, Timer1: IRremote uses Timer2, so no conflict

// Button codes of our remote (NEC, address 0x00), see HARDWARE.md
const uint8_t BTN_LEFT = 0x07, BTN_RIGHT = 0x09;
const uint8_t BTN_PLUS = 0x40, BTN_MINUS = 0x19;
const uint8_t BTN_1 = 0x0C, BTN_2 = 0x18, BTN_3 = 0x5E;
const uint8_t BTN_POWER = 0x45;            // from the reference table, not verified yet

LiquidCrystal lcd(12, 11, 5, 4, 3, 2);
RTC_DS3231 rtc;
Adafruit_BMP280 bmp;

const int SCREENS = 3;
int screen = 0;                            // 0 time+weather, 1 date, 2 min/max
int brightness = 4;                        // 0..5 steps
int savedBrightness = 4;                   // restored when POWER turns the backlight back on
const uint8_t LEVELS[] = {0, 10, 30, 70, 140, 255};   // PWM duty per step (eye is not linear)
float tMin = 1000, tMax = -1000;
const char *const DAYS[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};

// Set the clock to the compile time once per new firmware build.
// The build timestamp is kept in EEPROM, so a plain reset does not move the clock back.
void syncClockOncePerBuild() {
  const char stamp[] = __DATE__ " " __TIME__;           // e.g. "Nov 30 2026 16:05:12"
  bool same = true;
  for (unsigned i = 0; i < sizeof(stamp); i++)
    if (EEPROM.read(i) != (uint8_t)stamp[i]) { same = false; break; }
  if (same && !rtc.lostPower()) return;
  rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  for (unsigned i = 0; i < sizeof(stamp); i++) EEPROM.update(i, stamp[i]);
  Serial.println(F("clock set to build time"));
}

void showMessage(const __FlashStringHelper *line1, const String &line2) {
  lcd.clear();
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

void print2(int v) {                       // 7 -> "07"
  if (v < 10) lcd.print('0');
  lcd.print(v);
}

void draw(const DateTime &now, float t, float p) {
  lcd.setCursor(0, 0);
  if (screen == 0) {                       // 14:32:05 / 23.4C  748mmHg
    print2(now.hour()); lcd.print(':'); print2(now.minute()); lcd.print(':'); print2(now.second());
    lcd.print(F("        "));
    lcd.setCursor(0, 1);
    lcd.print(t, 1); lcd.print(F("C  "));
    lcd.print((int)(p / 133.322)); lcd.print(F("mmHg  "));
  } else if (screen == 1) {                // 30.11.2026 / Monday
    print2(now.day()); lcd.print('.'); print2(now.month()); lcd.print('.'); lcd.print(now.year());
    lcd.print(F("      "));
    lcd.setCursor(0, 1);
    lcd.print(DAYS[now.dayOfTheWeek()]);
    lcd.print(F("         "));
  } else {                                 // min 21.8C / max 24.1C
    lcd.print(F("min ")); lcd.print(tMin, 1); lcd.print(F("C     "));
    lcd.setCursor(0, 1);
    lcd.print(F("max ")); lcd.print(tMax, 1); lcd.print(F("C     "));
  }
}

void setBrightness(int b) {
  brightness = constrain(b, 0, 5);
  analogWrite(BACKLIGHT_PIN, LEVELS[brightness]);
  Serial.print(F("brightness ")); Serial.println(brightness);
}

// Returns true if a button changed what should be on the screen.
bool handleRemote() {
  if (!IrReceiver.decode()) return false;
  IRData &d = IrReceiver.decodedIRData;
  bool repeat = d.flags & IRDATA_FLAGS_IS_REPEAT;
  uint8_t cmd = d.command;
  IrReceiver.resume();                     // ready for the next frame right away
  if (d.protocol != NEC) return false;     // ignore noise and other remotes

  if (cmd == BTN_PLUS)  { setBrightness(brightness + 1); return false; }   // holding +/- keeps stepping
  if (cmd == BTN_MINUS) { setBrightness(brightness - 1); return false; }
  if (repeat) return false;                // screens switch once per press, not while held

  if (cmd == BTN_POWER) {                  // toggle backlight off / back to the previous level
    if (brightness > 0) { savedBrightness = brightness; setBrightness(0); }
    else setBrightness(savedBrightness > 0 ? savedBrightness : 4);
    return false;
  }

  int old = screen;
  if (cmd == BTN_RIGHT) screen = (screen + 1) % SCREENS;
  if (cmd == BTN_LEFT)  screen = (screen + SCREENS - 1) % SCREENS;
  if (cmd == BTN_1) screen = 0;
  if (cmd == BTN_2) screen = 1;
  if (cmd == BTN_3) screen = 2;
  if (screen == old) {
    if (cmd != BTN_LEFT && cmd != BTN_RIGHT && cmd != BTN_1 && cmd != BTN_2 && cmd != BTN_3) {
      Serial.print(F("unknown button 0x")); Serial.println(cmd, HEX);   // helps to find real codes
    }
    return false;
  }
  Serial.print(F("screen ")); Serial.println(screen + 1);
  lcd.clear();
  return true;
}

void setup() {
  Serial.begin(115200);
  pinMode(BACKLIGHT_PIN, OUTPUT);
  setBrightness(brightness);
  lcd.begin(16, 2);
  delay(1000);                             // clear start marker
  Serial.println(F("=== Weather station start ==="));

  if (!rtc.begin()) { showMessage(F("DS3231 not found"), F("check SDA/SCL")); while (true) {} }
  if (!bmp.begin(0x76, 0x58)) { showMessage(F("BMP280 not found"), F("check SDA/SCL")); while (true) {} }
  syncClockOncePerBuild();

  showMessage(F("Weather station"), F("<> page +- light"));
  delay(1500);
  lcd.clear();
  IrReceiver.begin(IR_PIN, DISABLE_LED_FEEDBACK);
}

void loop() {
  static unsigned long lastDraw = 0;
  bool changed = handleRemote();
  if (!changed && millis() - lastDraw < 500) return;   // redraw twice a second or right after a button
  lastDraw = millis();

  DateTime now = rtc.now();
  float t = bmp.readTemperature();
  float p = bmp.readPressure();            // Pa
  tMin = min(tMin, t);
  tMax = max(tMax, t);
  draw(now, t, p);

  Serial.print(F(">temp:")); Serial.println(t, 2);     // Teleplot graphs
  Serial.print(F(">mmHg:")); Serial.println(p / 133.322, 1);
}
