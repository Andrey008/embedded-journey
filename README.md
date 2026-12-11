# Embedded Journey

Learning embedded development from scratch: from Arduino to STM32, FreeRTOS, radio links and embedded Linux.
A 16-week hands-on plan (November 2026 – March 2027): minimum theory, maximum practice.

## Projects

| # | Project | Platform | What's inside | Video |
|---|---------|----------|---------------|-------|
| 01 | [Traffic light with pedestrian button](projects/01-traffic-light/) | Arduino Uno | GPIO, `millis()` state machine, debouncing, 7-segment display | [▶️](https://www.youtube.com/watch?v=e7iWiRZsFYM) |
| 02 | [Light theremin](projects/02-light-theremin/) | Arduino Uno | Oscilloscope, PWM, ADC, voltage divider, photoresistor, `tone()`, RGB mixing, calibration | [▶️](https://youtube.com/shorts/sSS71Y4ssPM) |
| 04 | [Weather station with IR remote](projects/04-weather-station/) | Arduino Uno | LCD 1602 (4-bit), I2C bus (DS3231 + BMP280), IR remote (NEC), PWM backlight, EEPROM | [▶️](https://www.youtube.com/shorts/0BDjAOw98dQ) |
| 05 | [Keypad code lock](projects/05-code-lock/) | Arduino Uno | 4×4 keypad scanning, relay module, passive buzzer, LCD 1602, millis() state machine | [▶️](https://youtube.com/shorts/woPmOLaoifo) |
| 06 | [Snake on an LED matrix](projects/06-matrix-snake/) | Arduino Uno | MAX7219 over SPI, joystick (ADC), ring buffer, buzzer | [▶️](https://youtube.com/shorts/08KRW8qasAc) |
| 08 | [Wi-Fi garland](projects/08-wifi-garland/) | ESP32-C6 | Wi-Fi web server (STA/AP, mDNS), WS2812B strip with FastLED, TXS0108E level shifter, power budget, non-blocking effects | — |

<!-- Add a row after each mini-project -->

## Repository layout

```
.
├── README.md          ← this file, project showcase
├── HARDWARE.md        ← hardware inventory: boards, sensors, voltages
├── BUGS.md            ← bug journal: what broke and how I fixed it
├── hardware/photos/   ← photos of boards and modules
├── docs/              ← notes, datasheets, calculations
└── projects/
    ├── _template/     ← template for a new project
    └── NN-name/       ← one project = one folder (01-traffic-light, 02-light-theremin…)
        ├── README.md  ← what it does, wiring, what I learned
        ├── src/       ← code (PlatformIO / CubeIDE project)
        └── media/     ← photos, schematics, GIFs, oscilloscope screenshots
```

## Starting a new project

```bash
cp -r projects/_template projects/02-light-theremin
```

## Skills

Arduino · ESP32 · STM32 (HAL, CubeMX) · FreeRTOS · GPIO/PWM/ADC · I2C/SPI/UART · DMA · PID · nRF24/LoRa · Raspberry Pi / Linux · oscilloscope, logic analyzer, soldering
