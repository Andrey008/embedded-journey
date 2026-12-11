// Step 8: Wi-Fi garland. Steps 3 + 7 together: the ESP serves a web page with
// effect buttons, a colour picker and a brightness slider, and runs the effects at the same time.
// Open http://garland.local (or the IP from Serial) on a phone in the same Wi-Fi.
// If the router is not reachable in 15 s, the ESP starts its own network "garland" (AP mode): http://192.168.4.1
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <FastLED.h>
#include "secrets.h"

const int DATA_PIN = 2;
const int BUTTON_PIN = 9;              // BOOT: next effect, still works without a phone
const int NUM_LEDS = 148;
const int LIMIT_MA = 800;              // bench PSU (1 A). With the 5 V 5 A adapter: 4000
const char* AP_SSID = "garland";
const char* AP_PASS = "garland123";

CRGB leds[NUM_LEDS];
WebServer server(80);

// --- state that the web page changes ---
const char* NAMES[] = {"solid", "rainbow", "comet", "twinkle"};
const int NUM_EFFECTS = 4;
int effect = 1;
CRGB color = CRGB(255, 120, 20);       // warm orange: used by solid, comet and twinkle
uint8_t brightness = 128;              // 0..255; the power limit still applies on top of it

// --- effects: one frame per call, never wait ---

void solid() { fill_solid(leds, NUM_LEDS, color); }

void rainbow() {
  static uint8_t hue = 0;
  fill_rainbow(leds, NUM_LEDS, hue++, 3);
}

void comet() {
  static int pos = 0;
  fadeToBlackBy(leds, NUM_LEDS, 40);
  leds[pos] = color;
  pos = (pos + 1) % NUM_LEDS;
}

void twinkle() {
  fadeToBlackBy(leds, NUM_LEDS, 8);
  if (random8() < 80) {
    CRGB star = color;
    star.nscale8(random8(120, 255));   // the chosen colour, at a random brightness
    leds[random16(NUM_LEDS)] = star;
  }
}

// --- web part ---

const char PAGE[] = R"html(<!doctype html>
<html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Garland</title>
<style>
  body { font-family: sans-serif; max-width: 420px; margin: 2rem auto; padding: 0 1rem; background: #111; color: #eee; }
  h1 { font-weight: 300; }
  .fx { display: grid; grid-template-columns: 1fr 1fr; gap: .6rem; }
  .fx button { font-size: 1.1rem; padding: .9rem; border: 0; border-radius: .7rem; background: #333; color: #eee; }
  .fx button.on { background: #fc3; color: #111; }
  label { display: block; margin-top: 1.5rem; }
  input[type=color] { width: 100%; height: 3rem; border: 0; background: none; }
  input[type=range] { width: 100%; }
</style></head>
<body>
  <h1>Garland</h1>
  <div class="fx" id="fx"></div>
  <label>Colour <input type="color" id="color"></label>
  <label>Brightness <span id="briv"></span><input type="range" id="bri" min="0" max="255"></label>
  <script>
    const NAMES = ['solid', 'rainbow', 'comet', 'twinkle'];
    const $ = id => document.getElementById(id);

    // Draw the effect buttons once.
    NAMES.forEach((n, i) => {
      const b = document.createElement('button');
      b.textContent = n;
      b.onclick = () => send({ effect: i });
      $('fx').appendChild(b);
    });

    // Show the state the ESP reports back.
    function show(s) {
      [...$('fx').children].forEach((b, i) => b.className = i === s.effect ? 'on' : '');
      $('color').value = s.color;
      $('bri').value = s.bri;
      $('briv').textContent = s.bri;
    }

    // GET /set?effect=2  or  /set?color=ff8800  or  /set?bri=100 ; the answer is the new state as JSON.
    async function send(params) {
      const r = await fetch('/set?' + new URLSearchParams(params));
      show(await r.json());
    }

    // Colour and slider fire many events while dragging: send at most one request every 100 ms.
    let timer = null, pending = {};
    function sendSoon(params) {
      Object.assign(pending, params);
      if (timer) return;
      timer = setTimeout(() => { send(pending); pending = {}; timer = null; }, 100);
    }
    $('color').oninput = e => sendSoon({ color: e.target.value.slice(1) });   // "#ff8800" -> "ff8800"
    $('bri').oninput = e => { $('briv').textContent = e.target.value; sendSoon({ bri: e.target.value }); };

    fetch('/state').then(r => r.json()).then(show);
  </script>
</body></html>)html";

// Current state as JSON, e.g. {"effect":1,"color":"#ff7814","bri":128}
void sendState() {
  char json[64];
  snprintf(json, sizeof(json), "{\"effect\":%d,\"color\":\"#%02x%02x%02x\",\"bri\":%d}",
           effect, color.r, color.g, color.b, brightness);
  server.send(200, "application/json", json);
}

void handleSet() {
  if (server.hasArg("effect")) {
    int e = server.arg("effect").toInt();
    if (e >= 0 && e < NUM_EFFECTS && e != effect) {   // ignore nonsense values from the URL
      effect = e;
      FastLED.clear();
    }
  }
  if (server.hasArg("color")) {
    uint32_t c = strtoul(server.arg("color").c_str(), nullptr, 16);   // "ff8800" -> 0xFF8800
    color = CRGB(c >> 16, (c >> 8) & 0xFF, c & 0xFF);
  }
  if (server.hasArg("bri")) {
    brightness = constrain(server.arg("bri").toInt(), 0, 255);
    FastLED.setBrightness(brightness);   // the slider sets brightness; setMaxPower still caps the current
  }
  Serial.printf("effect %s, color #%02x%02x%02x, bri %d\n", NAMES[effect], color.r, color.g, color.b, brightness);
  sendState();
}

void startWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.printf("connecting to \"%s\"", WIFI_SSID);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    Serial.print('.');
    delay(500);                        // ok here: setup() runs once, the strip shows its first frame afterwards
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\nconnected, open http://garland.local or http://%s\n", WiFi.localIP().toString().c_str());
  } else {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);
    Serial.printf("\nno router, own network \"%s\" (password %s), open http://%s\n",
                  AP_SSID, AP_PASS, WiFi.softAPIP().toString().c_str());
  }
  MDNS.begin("garland");               // answers to garland.local, so you don't need to look up the IP
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("=== Wi-Fi garland ===");
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, LIMIT_MA);
  FastLED.setBrightness(brightness);
  FastLED.clear(true);                 // dark strip while Wi-Fi connects

  startWifi();
  server.on("/", [] { server.send(200, "text/html", PAGE); });
  server.on("/state", sendState);
  server.on("/set", handleSet);
  server.begin();
}

void loop() {
  server.handleClient();               // 1. answer the phone, if it asked something

  static bool wasPressed = false;      // 2. BOOT button: next effect
  static unsigned long lastPress = 0;
  bool pressed = digitalRead(BUTTON_PIN) == LOW;
  if (pressed && !wasPressed && millis() - lastPress > 200) {
    lastPress = millis();
    effect = (effect + 1) % NUM_EFFECTS;
    FastLED.clear();
    Serial.printf("button: effect %s\n", NAMES[effect]);
  }
  wasPressed = pressed;

  static unsigned long lastFrame = 0;  // 3. one animation frame every 20 ms
  if (millis() - lastFrame >= 20) {
    lastFrame = millis();
    switch (effect) {
      case 0: solid(); break;
      case 1: rainbow(); break;
      case 2: comet(); break;
      case 3: twinkle(); break;
    }
    FastLED.show();
  }
}
