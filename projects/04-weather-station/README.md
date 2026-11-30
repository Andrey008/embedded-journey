# 04 · Weather Station with IR Remote

> Week: W03 · Platform: Arduino Uno

🎥 Video: https://www.youtube.com/shorts/0BDjAOw98dQ

## Progress videos
- Weather station with IR remote: backlight on, contrast, live temperature, screens and brightness from the remote. 🎥 https://www.youtube.com/shorts/0BDjAOw98dQ

## What it does
A desk weather station: time, temperature and pressure on a 16×2 LCD. A cheap IR remote flips between three screens and dims the backlight. The clock keeps time with the power off (coin cell on the DS3231).

| Screen | Line 1 | Line 2 |
|--------|--------|--------|
| 1 | `17:54:01` | `25.1C  762mmHg` |
| 2 | `30.11.2026` | `Monday` |
| 3 | `min 24.9C` | `max 26.3C` (since power-on) |

| Remote button | Action |
|---------------|--------|
| ← / → | previous / next screen |
| 1 / 2 / 3 | jump to a screen |
| + / − | backlight brightness, 6 steps (hold to repeat) |
| POWER | backlight off / back to the previous level |

## Hardware
| Component | Qty | Notes |
|-----------|-----|-------|
| Arduino Uno (Funduino clone) | 1 | ATmega328P, 5V logic |
| LCD 1602A | 1 | No I2C backpack, parallel 4-bit mode. Pin header soldered by me |
| 10 kΩ potentiometer | 1 | LCD contrast |
| 220 Ω resistor | 1 | Backlight current limit |
| DS3231 RTC module | 1 | I2C `0x68` + AT24C32 EEPROM `0x57`, powered from 3.3V |
| BMP280 | 1 | Sold as "GY-BME280", chip id `0x58` says BMP280: no humidity. I2C `0x76`, 3.3V |
| KY-022 IR receiver | 1 | Pins `S` · `+` (unlabeled middle) · `−` |
| IR remote | 1 | 21-key NEC remote, address `0x00` |

## Wiring
| Uno pin | Connected to | Notes |
|---------|--------------|-------|
| 5V / GND | breadboard + / − rails | LCD, IR receiver, contrast pot |
| 3.3V | DS3231 VCC, BMP280 VCC | Both modules are 3.3V parts |
| A4 / A5 | SDA / SCL of both modules | One shared I2C bus |
| D12, D11 | LCD RS, E | |
| D5, D4, D3, D2 | LCD D4, D5, D6, D7 | 4-bit mode, LCD D0–D3 unused, RW tied to GND |
| D9 | 220 Ω → LCD backlight A | PWM brightness |
| D7 | KY-022 `S` | IR input |

Contrast: pot ends to 5V and GND, wiper to LCD V0.

## How it works
**Two buses, two styles.** The LCD uses 6 parallel wires and gets half a byte per strobe of `E`. The clock and the sensor share just 2 wires (I2C) and are picked by address. An [I2C scanner](../03-sensors/steps/06-i2c-scan.cpp) found `0x57`, `0x68`, `0x76`, and reading register `0xD0` exposed the BMP280-instead-of-BME280 swap.

**Setting the clock.** On the first boot of a new build the sketch writes the compile time (`__DATE__ __TIME__`) into the DS3231 and stores that stamp in the Uno's EEPROM. A reset with the same build does not move the clock back.

**Remote.** `IRremote` decodes NEC frames. Holding a button sends "repeat" frames: brightness follows them, screen switching ignores them, so one press = one screen. Unknown buttons are printed to Serial to find their codes.

**Timer conflict avoided.** `IRremote` uses Timer2, which also drives PWM on pins 3 and 11. The backlight sits on pin 9 (Timer1), so they don't fight.

**Pressure.** BMP280 gives pascals; `Pa / 133.322` = mmHg.

Serial at 115200 sends `>temp` and `>mmHg` for [Teleplot](https://marketplace.visualstudio.com/items?itemName=alexnesnes.teleplot).

## What I learned
- I2C: many devices on two wires, addresses, a scanner as the first debugging tool.
- Never trust the listing: check the chip id. My "BME280" is a BMP280.
- A blank LCD with a row of solid blocks = powered but not initialized (or contrast off), not a dead display.
- Libraries share hardware timers: pick PWM pins that don't collide.
- Upload fails with `protocol error` when another program (Teleplot, serial monitor) holds the port.

## Problems
- Upload kept failing with `stk500 protocol error, resp=0x3d`: the bytes were text from the running sketch, because the serial monitor still had the port open. Closing it and replugging USB fixed it.
- PlatformIO rebuilds by file content, not timestamp, so `touch` didn't produce a new build time. A clean build did.
