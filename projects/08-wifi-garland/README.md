# 08 · Wi-Fi Garland

> Week: W05 · Platform: ESP32-C6 (Arduino core 3.x via pioarduino)

## What it does
A 4.9 m addressable LED strip (148 × WS2812B) controlled from a phone. The ESP32-C6 serves a small web page with effect buttons, a colour picker and a brightness slider, and runs the animation at the same time.

- Effects: **solid**, **rainbow**, **comet** (a dot with a fading tail), **twinkle** (random stars).
- Open `http://garland.local` (mDNS) or the IP printed to Serial.
- No router within 15 s → the ESP starts its own network `garland` (AP mode), page at `http://192.168.4.1`.
- The BOOT button on the board also cycles the effects, no phone needed.
- The current is capped in code, whatever the slider says.

## Hardware
| Component | Qty | Notes |
|-----------|-----|-------|
| ESP32-C6-WROOM-1 dev board | 1 | RISC-V 160 MHz, Wi-Fi 6 (2.4 GHz only), **3.3V logic**. Flashed over the native `USB` port |
| WS2812B strip, 30 LED/m | 4.9 m | 148 LEDs, 5V, data in on `DIN` (follow the arrows) |
| TXS0108E level shifter | 1 | 3.3V → 5V for the data line. `OE` must be tied to `VA` |
| 330 Ω resistor | 1 | In series with `DIN`: damps ringing, protects the first LED |
| Electrolytic capacitor | 1 | Across the strip supply. 22 µF for now, 470–1000 µF planned |
| Bench power supply | 1 | 5.0V, current limit 1 A |

## Wiring
ESP and TXS0108E sit on one breadboard; the top rails carry 5V and GND from the bench supply.

| From | To | Notes |
|------|----|-------|
| PSU + / − | top + / − rails | 5V for the strip and the shifter's B side |
| ESP `G` | − rail | **common ground** with the PSU |
| ESP `3V3` | TXS `VA` | low side |
| TXS `VA` | TXS `OE` | enables the outputs |
| + rail | TXS `VB` | high side, 5V |
| − rail | TXS `GND` | |
| ESP `GPIO2` | TXS `A1` | data, 3.3V |
| TXS `B1` | 330 Ω → strip `DIN` | data, 5V |
| + / − rails | strip `+5V` / `GND` | |
| capacitor | + / − rails | stripe (−) to GND |

The ESP itself is powered over USB. Its `5V` pin stays unconnected: two supplies on one rail would fight.

Hole-by-hole layout: [steps/step5.wiring.json](steps/step5.wiring.json).

## How it works
**One loop, three jobs.** `loop()` never waits. On every pass it answers a pending HTTP request (`server.handleClient()`), checks the button, and every 20 ms draws one animation frame and sends it out. Each effect draws a single frame and returns; its state (comet position, rainbow offset) lives in `static` variables. That is what lets the web server and the animation share one single-core chip.

**HTTP API.** The page is a raw string in flash. One endpoint changes everything: `GET /set?effect=2`, `/set?color=ff8800`, `/set?bri=100`. The response is the new state as JSON (`{"effect":2,"color":"#ff8800","bri":100}`) and the page redraws itself from it, so the phone always shows what the strip is really doing. Input is validated: an unknown effect number is ignored and brightness is clamped to 0–255. The colour picker and the slider are throttled on the page to one request per 100 ms.

**Power limit.** `FastLED.setMaxPowerInVoltsAndMilliamps(5, LIMIT_MA)` dims every frame that would exceed the budget. The brightness slider only sets `setBrightness()`, so it cannot get around the limit.

**Wi-Fi password.** It lives in `include/secrets.h`, which is git-ignored. A template is in [include/secrets.example.h](include/secrets.example.h).

**Flash layout.** Wi-Fi + FastLED take ~1.25 MB, the default 1.3 MB app partition was 95% full. The `huge_app.csv` partition table gives the program 3 MB (no OTA, we flash over USB).

## Power budget
| | Value |
|---|---|
| LEDs | 148 (30 LED/m × 4.9 m, counted with a test pattern) |
| Worst case per LED (full white) | ~60 mA (20 mA per colour channel) |
| Worst case strip | 148 × 0.06 = **8.9 A** |
| Planned mains adapter | 5V 5 A → code limit **4000 mA** (20% headroom) |
| Bench supply now | 1 A limit → code limit **800 mA** |
| Measured, full white with the 800 mA limit | **0.43 A** at 4.9V |

The real strip draws ~55% of what FastLED's model predicts, so the limit is conservative. Full white over the whole strip is never reached anyway; typical effects light a fraction of it.

## Measurements
![DIN on the DSO138](media/scope-din.jpg)

The data line on a DSO138 at 1 ms/div. One frame is a burst of 148 × 24 bits × 1.25 µs = **4.4 ms**, then silence until the next frame. The burst is only ~2V tall, not 5V: the DSO138's ~200 kHz input bandwidth can't follow the 800 kHz bits, so it shows roughly their average (a `0` bit is high ~32% of the time, a `1` bit ~64%). The hump inside the burst is aliasing: at this timebase the scope samples every 20–40 µs, close to the 30 µs a single LED takes. Individual bits need a logic analyzer.

## Steps
| Step | File | What |
|------|------|------|
| 1 | [01-blink.cpp](steps/01-blink.cpp) | Onboard WS2812 on GPIO8, chip info |
| 3 | [03-wifi-toggle.cpp](steps/03-wifi-toggle.cpp) | Web server with one toggle button, STA and AP mode |
| 5 | [05-strip-test.cpp](steps/05-strip-test.cpp) | Strip test: all dim → count marks (every 10th LED) → white with the power limit |
| 5b | [05b-din-check.cpp](steps/05b-din-check.cpp) | GPIO2 3 s HIGH / 3 s LOW to follow the data path with a multimeter |
| 7 | [07-effects.cpp](steps/07-effects.cpp) | Rainbow, comet, twinkle on `millis()` |
| 8 | [08-wifi-garland.cpp](steps/08-wifi-garland.cpp) | The final project (same as `src/main.cpp`) |

## What I learned
- **Common ground first.** The PSU minus and the ESP ground were on different rails: the strip flickered random colours, and voltages "depended on where the black probe was" (10V vs 5V). Same circuit, one wire moved, everything fine.
- **Measure `OE` on a level shifter.** A loose `VA → OE` jumper left the TXS0108E disabled: `A1` switched 0/3.3V, `B1` stayed put. Second time with the same bug (the first was an RC522 module).
- **A multimeter can't see fast signals.** On live strip data it reads ~40 mV. A tiny firmware that toggles the pin every 3 s turns the multimeter into a perfectly good logic probe.
- **Send the frame again.** A strip powered up after the ESP stays dark. The test firmware now resends the frame 5 times a second.
- **Two USB ports on one board are not the same.** Flashing through the `UART` port (WCH CH343 bridge) failed on macOS with checksum errors; the chip's native USB port works without drivers.
- Web dev skills transfer directly: routes, JSON, `fetch`, throttling. The new part is that the server shares a 160 MHz single core with an animation and must never block.

## Problems
Bigger bugs are in [BUGS.md](../../BUGS.md): ESP32-C6 upload checksum error (2026-12-10), strip flicker / TXS0108E `OE` (2026-12-11).

## Next
- Mains adapter 5V 5 A + 1000 µF capacitor, code limit 4000 mA.
- W06: cut the strip into a matrix behind glass, the LED "TV".
