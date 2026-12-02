# 06 · Snake on an LED Matrix

> Week: W03 · Platform: Arduino Uno

## What it does
The classic snake game on a 32×8 LED matrix (four 8×8 blocks with MAX7219 drivers), steered with an analog joystick. A passive buzzer beeps on every eaten dot and plays a falling tune on game over.

- Press the stick to start; press again to pause / resume.
- The blinking dot is food: +1 length, a bit faster each time (220 ms → 90 ms per step).
- Edges wrap around (an 8-row field with walls is too cramped).
- Biting yourself: the snake blinks 3 times and the score is shown.

## Hardware
| Component | Qty | Notes |
|-----------|-----|-------|
| Arduino Uno (Funduino clone) | 1 | ATmega328P, 5V logic |
| LED matrix 1088AS ×4 with MAX7219 | 1 | SPI (write only), 5V, library `MD_Parola` / `MD_MAX72XX`, type `FC16_HW` |
| Joystick KY-023 | 1 | Two 10 kΩ pots + push button, pins `GND +5V VRx VRy SW` |
| Passive buzzer | 1 | Driven with `tone()` |
| 220 Ω resistor | 1 | Buzzer current limit |

## Wiring
| Uno pin | Connected to | Notes |
|---------|--------------|-------|
| 5V / GND | breadboard top + / − rails | matrix, joystick |
| D11 (MOSI) | matrix `DIN` | hardware SPI |
| D13 (SCK) | matrix `CLK` | hardware SPI |
| D10 | matrix `CS` | any free pin works |
| A0 / A1 | joystick `VRx` / `VRy` | 0…1023, ~512 in the centre |
| D2 | joystick `SW` | `INPUT_PULLUP`, LOW when pressed |
| D9 | 220 Ω → buzzer + | D13 is taken by SPI |

The matrix lies with its input side on the right, so the picture is rotated 180°: `PA_FLIP_UD` + `PA_FLIP_LR` for text, and a row flip in the game's own `dot()` function.

## How it works
**Ring buffer.** Each cell is one byte (`x + y·32`). The body lives in a 256-byte ring buffer: the head index moves forward, the tail is `len − 1` cells behind it. Nothing is shifted when the snake moves, so a step costs the same for length 3 and length 200. UART and DMA buffers on bigger MCUs work the same way.

**Occupancy map.** 32 bytes, one per column, bit `y` set where the snake is. "Did I bite myself?" and "where can food go?" are single bit checks instead of scanning the whole body.

**Two libraries, one matrix.** `MD_Parola` prints the title and the score; `getGraphicObject()` gives the underlying `MD_MAX72XX` for raw pixels during the game.

**Joystick.** Each axis is a potentiometer read by the ADC. Below 300 or above 724 counts as a push, the middle is a dead zone. A turn is accepted only across the current direction, so the snake can't reverse into itself.

**Calibration first.** [Step 1](steps/01-joystick-dot.cpp) is a dot you move around with the stick, and the top-left corner blinks at startup. It proved the axis and screen directions in one go before writing the game.

## What I learned
- MAX7219 modules have an input (`DIN`) and an output (`DOUT`) side; wiring the wrong one gives a dark matrix.
- Mirroring the picture also mirrors the scroll direction.
- A joystick is just two potentiometers and a button.
- A ring buffer + bitmap keeps a game loop fast on a 2 KB RAM chip (the game uses 30%).

## Progress videos
- Snake on an LED matrix: the full game, title screen → joystick play → game over with the score. 🎥 https://youtube.com/shorts/08KRW8qasAc
