# 05 · Keypad Code Lock

> Week: W03 · Platform: Arduino Uno

🎥 Video: https://youtube.com/shorts/woPmOLaoifo

## Progress videos
- Keypad code lock with relay: wrong PIN, right PIN, relay click. 🎥 https://youtube.com/shorts/woPmOLaoifo

## What it does
A PIN-code lock: type the code on a 4×4 membrane keypad, press `#`, and a relay clicks "open" for 3 seconds. The LCD shows stars instead of digits, the buzzer gives feedback.

| Input | Result |
|-------|--------|
| `1234#` | "Access granted", high double beep, relay on for 3 s |
| wrong PIN + `#` | long low tone, "Tries left: N" |
| 3 wrong PINs in a row | "LOCKED", 30 s countdown, keypad ignored |
| `*` | clear what was typed |
| `A`–`D` | ignored |

## Hardware
| Component | Qty | Notes |
|-----------|-----|-------|
| Arduino Uno (Funduino clone) | 1 | ATmega328P, 5V logic |
| 4×4 membrane keypad | 1 | 8 wires: rows R1–R4, columns C1–C4 |
| LCD 1602A | 1 | Parallel 4-bit mode, same as [04](../04-weather-station/) |
| 10 kΩ potentiometer | 1 | LCD contrast |
| Relay module JQC-3FF-S-Z | 1 | Pins `S` `+` `−`; transistor and flyback diode on board, HIGH = on |
| Passive buzzer | 1 | Driven with `tone()` |
| 220 Ω resistor | 2 | LCD backlight, buzzer |

## Wiring
| Uno pin | Connected to | Notes |
|---------|--------------|-------|
| 5V / GND | breadboard top + / − rails | LCD, relay module, contrast pot |
| D12, D11 | LCD RS, E | |
| D5, D4, D3, D2 | LCD D4, D5, D6, D7 | 4-bit mode, RW tied to GND |
| — | + rail → 220 Ω → LCD backlight A | backlight always on |
| A0, A1, A2, A3 | keypad rows R1–R4 (connector sockets 1–4) | analog pins used as digital |
| D6, D7, D8, D9 | keypad columns C1–C4 (sockets 5–8) | |
| D13 | 220 Ω → buzzer + | |
| D10 | relay module `S` | |

Pins 2–13 plus A0–A3: 16 of the Uno's 18 free I/O pins.

## How it works
**Keypad scanning.** 16 keys on 8 wires: the `Keypad` library drives one row LOW at a time and reads which column follows it (the columns have internal pull-ups). A key at row 2, column 3 only connects R2 to C3.

**State machine.** The sketch is always in one of three states: `S_ENTER` (typing), `S_OPEN` (relay on, keys ignored) and `S_LOCKED` (countdown). Timing uses `millis()`, so the loop never blocks for 3 or 30 seconds.

**Relay.** The coil needs ~70 mA, an Uno pin gives 20 mA max. The module has its own transistor: pin 10 only switches it, the coil current comes from the 5V rail. The diode on the module eats the voltage spike when the coil turns off.

Step sketches: [01-keypad](steps/01-keypad.cpp) (show pressed key), [02-buzzer](steps/02-buzzer.cpp) (+ click per key).

## What I learned
- A matrix keypad is just switches: no power wires, scanning does the work.
- Analog pins A0–A5 are ordinary digital pins too.
- A relay "module" is not a bare relay: it already contains the driver, so no ULN2003 needed. Check the photos before planning the circuit.
- Breadboard rails on the bottom side are not connected to anything until you add jumpers.
- Library macros can collide with your names: `Keypad.h` defines `OPEN`, so my enum used `S_OPEN`.

## Problems
- LCD backlight dark after rewiring: the `K` pin (column 45) had lost its wire to GND.
- Buzzer silent: its GND wire went into the bottom rail, which wasn't connected.
- LCD text fades while the relay is on: the ~70 mA coil current sags the USB 5V rail, and LCD contrast depends on VDD − V0. Separate GND wire for the relay and contrast tuned with the relay on.
