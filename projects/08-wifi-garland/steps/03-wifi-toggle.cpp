// Step 3: a web server on the ESP32-C6 with one button that toggles the onboard RGB LED.
// STA mode: the ESP joins your router like a phone does and prints its IP to Serial.
// AP mode (USE_AP = true): the ESP creates its own Wi-Fi network, the phone joins it directly.
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "secrets.h"                   // WIFI_SSID / WIFI_PASS, not committed (see secrets.example.h)

const bool USE_AP = false;             // false = join the router (STA), true = be the access point (AP)
const char* AP_SSID = "esp32-c6";      // network name in AP mode
const char* AP_PASS = "garland123";    // min 8 chars, otherwise the AP refuses to start

const int RGB_PIN = 8;                 // onboard WS2812
const uint8_t BRIGHT = 40;

WebServer server(80);                  // HTTP server on port 80, like any website
bool ledOn = false;

// The page lives in flash as one string. R"html( ... )html" is a raw string: quotes inside need no escaping.
// The "html" label matters: the plain R"( ... )" form would end at the first )" in the text, e.g. in onclick="toggle()".
const char PAGE[] = R"html(<!doctype html>
<html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32-C6</title>
<style>
  body { font-family: sans-serif; text-align: center; margin-top: 15vh; }
  button { font-size: 2rem; padding: 1rem 3rem; border-radius: 1rem; border: 0; }
  .on  { background: #fc3; } .off { background: #ccc; }
</style></head>
<body>
  <h1>ESP32-C6</h1>
  <button id="b" onclick="toggle()">...</button>
  <script>
    const b = document.getElementById('b');
    function show(state) { b.textContent = state; b.className = state; }
    async function toggle() { show(await (await fetch('/toggle')).text()); }
    fetch('/state').then(r => r.text()).then(show);   // show the real state on page load
  </script>
</body></html>)html";

void applyLed() {
  rgbLedWrite(RGB_PIN, ledOn ? BRIGHT : 0, ledOn ? BRIGHT : 0, ledOn ? BRIGHT : 0);  // white or off
}

// Handlers: one function per URL, like routes in Express.
void handleRoot()   { server.send(200, "text/html", PAGE); }
void handleState()  { server.send(200, "text/plain", ledOn ? "on" : "off"); }
void handleToggle() {
  ledOn = !ledOn;
  applyLed();
  Serial.printf("%lu ms: toggle -> %s\n", millis(), ledOn ? "on" : "off");
  server.send(200, "text/plain", ledOn ? "on" : "off");
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("=== ESP32-C6 web toggle ===");
  applyLed();

  if (USE_AP) {
    WiFi.softAP(AP_SSID, AP_PASS);     // start our own network
    Serial.printf("AP \"%s\" up, open http://%s\n", AP_SSID, WiFi.softAPIP().toString().c_str());
  } else {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);  // join the router; this runs in the background
    Serial.printf("connecting to \"%s\"", WIFI_SSID);
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED) {      // wait, printing a dot every 0.5 s
      if (millis() - start > 20000) {            // 20 s without success: report and reboot
        Serial.printf("\nfailed, status %d. Wrong password or a 5 GHz-only network? Rebooting\n", WiFi.status());
        delay(2000);
        ESP.restart();
      }
      Serial.print('.');
      delay(500);
    }
    Serial.printf("\nconnected, RSSI %d dBm, open http://%s\n", WiFi.RSSI(), WiFi.localIP().toString().c_str());
  }

  server.on("/", handleRoot);          // register routes
  server.on("/state", handleState);
  server.on("/toggle", handleToggle);
  server.begin();
}

void loop() {
  server.handleClient();               // check for a new HTTP request and run its handler; must be called often
}
