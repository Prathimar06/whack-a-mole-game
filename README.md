# Whack-a-Mole on ARM7 (LPC2138/2148)

Reaction game in Embedded C. An LED lights up; press the matching button within 1.5 s.
Score and misses show on a 16x2 LCD. Game ends after 5 misses.

![Schematic](images/schematic.png)

## Tools
Embedded C, Keil uVision, Proteus 8

## Pin map
| Part | Pins |
|---|---|
| LEDs D1-D4 | P0.0-P0.3 |
| Buttons 1-4 | P0.4-P0.7 (active high) |
| LCD D0-D7 | P1.16-P1.23 |
| LCD RS / E | P0.8 / P0.9 |
| LCD RW | GND |

## How it works
- Timer0 provides millisecond timing for delays and the response window.
- Buttons are polled; a wrong button or timeout counts as a miss.
- The random sequence is seeded from the time of the first button press.

## Run
1. Build `src/main.c` in Keil (with `Startup.s`) and generate the HEX file.
2. Open the Proteus project in `proteus/`.
3. Double-click the MCU, load the HEX file, press Play.

## Future work
Interrupt-driven buttons, difficulty levels.
