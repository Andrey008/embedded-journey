# 07 · RC Car Revival

> Week: W04 · Task: EMB-5 · Platform: Arduino Uno (motor basics) → Arduino Nano (car)

🎥 Video: _TBD_

## What it does
**Part 1 (done): motor basics on the Uno**, one sketch per step in [steps/](steps/):

| Step | Sketch | What |
|------|--------|------|
| 1 | [01-power.cpp](steps/01-power.cpp) | Separate motor supply on the bottom rails, common ground |
| 2 | [02-servo.cpp](steps/02-servo.cpp) | SG90 servo, pulse width checked on the oscilloscope |
| 3 | [03-dc-motor.cpp](steps/03-dc-motor.cpp) | DC motor PWM ramp both ways through an H-bridge |
| 4 | [04-stepper.cpp](steps/04-stepper.cpp) | 28BYJ-48 + ULN2003, turn by N degrees typed in Serial |
| 5 | [05-relay.cpp](steps/05-relay.cpp) | Relay coil current: why a transistor and a diode |
| 6 | [06e-fc03-remote.cpp](steps/06e-fc03-remote.cpp) | RPM with an FC-03 slot sensor on an interrupt, storm-proof, period-based, controlled from a web dashboard |

[tools/dashboard.html](tools/dashboard.html): two round gauges (power %, RPM) reading the Uno over Web Serial in Chrome, with Start / Stop / power slider.
Cardboard encoder disk and motor stand: [media/encoder-rig-a4.svg](media/encoder-rig-a4.svg) (print A4 at 100 %).

**Part 2 (next):** an old toy car brought back to life with an Arduino Nano, an MX1508 motor driver and an HC-06 Bluetooth module, driven from an Android phone, with an HC-SR04 that stops it before walls.

## Hardware
| Component | Qty | Notes |
|-----------|-----|-------|
| | | |

## Wiring
| Nano pin | Connected to | Notes |
|----------|--------------|-------|
| | | |

## Measurements
| What | Value | How |
|------|-------|-----|
| SG90 pulse, 0° | ~0.5 ms (library sends 544 µs) | DSO138 on the signal wire, 0.5 ms/div |
| SG90 pulse, 180° | ~2.4 ms (library sends 2400 µs) | same |
| SG90 pulse period | 20 ms | same |
| SG90 supply | 5 V, needs a 1.2–1.5 A limit: at 0.8 A it clicks before every move (start current trips the limit) | bench PSU |
| Kit DC motor start PWM | whines at 15, turns reliably from **30** of 255 (~12 %, ~0.7 V average at 6 V), no load. IBT_2 (BTS7960) used instead of the burnt MX1508 | Serial + ears |
| Kit DC motor current, PWM 180 | **0.28 A**, PSU showing 5.2 V, no load on the shaft | PSU display |
| Kit motor rpm vs PWM (6 V, IBT_2, no load, 1-slot disk) | 60 → 3 960 · 90 → 4 320 · 120 → 4 800 · 150 → 5 520 · 180 → 5 760 · 210 → 6 240 · 255 → **6 600** rpm. Settles ~1.5–2 s after a PWM change | FC-03 + interrupt, 0.5 s window |
| Relay coil current | ~60 mA at 5 V (pin limit ~20 mA → transistor on the module does the switching) | multimeter in series with the module's `+` |
| Old PSU croc leads | 6 Ω + 2 Ω: servo saw 4.0 V with 5.5 V set. Replaced with 0.2 / 0.4 Ω leads | multimeter |

Still to measure: motor currents (free run / stall).

## What I learned
- A bench PSU display shows the voltage at its terminals, not at the load: bad croc leads (8 Ω) ate 1.5 V and the servo would not move.
- A current limit that is too low makes a servo "click" instead of turning: the start current trips it.
- An H-bridge has a hard supply limit: 13 V instead of 6 killed the MX1508 (smoke, a red spot on the chip).
- A "frozen" program can be an interrupt storm: the FC-03 comparator has no hysteresis and chatters on every edge.
  Fix: switch the interrupt off after a pulse and back on when the pin is quiet.
- Measuring the time between pulses gives a smooth RPM even with one slot; counting pulses per window does not.

## Problems
- Burnt MX1508 (13 V from the PSU): steps 3 and 6 were done on an IBT_2 (BTS7960) instead, two new MX1508 to buy for the car.
- FC-03 on an 8-slot disk never counted reliably even with the storm-proof code; a disk with one wide slot works. Proper fix: 0.1 µF from D2 to GND.
- Full stories: [BUGS.md](../../BUGS.md).

## Progress videos
- A toy RC car on Arduino and Bluetooth: the toy car rebuilt on an Uno with a soldered proto shield, MX1508, HC-05 and HC-SR04, running a demo routine started from a small Android app. 🎥 https://youtube.com/shorts/c29zCWReWwc
