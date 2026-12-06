# AD9833 frequency generator firmware

Firmware for ATmega88PA-PU, standalone ATmega328P and Arduino Nano (ATmega328P).
Written in C for `avr-gcc`/`avr-libc`. No Arduino IDE and no Arduino Core are used.

## Build targets

```sh
make                         # ATmega88PA, default 8 MHz
make atmega88pa              # ATmega88PA-PU, ISP programming
make atmega328p              # standalone ATmega328P, default 16 MHz
make nano                    # Nano ATmega328P, default 16 MHz
```

The HEX files are created separately:

- `build/atmega88pa/generator.hex`
- `build/atmega328p/generator.hex`
- `build/nano/generator.hex`

Clock defaults can be overridden, e.g. `make TARGET=atmega328p F_CPU=8000000UL`.

## Programming

### ATmega88PA-PU and standalone ATmega328P via AVRISP mkII

```sh
make flash-isp TARGET=atmega88pa
make flash-isp TARGET=atmega328p
```

The programmer is `avrispmkII`, USB port is `usb`, and the ISP clock is set to 10 kHz (`-B 10`). Override with `PROGRAMMER=... ISP_PORT=...` if necessary.

### Arduino Nano through its bootloader

```sh
make flash-nano PORT=/dev/ttyUSB0 BAUD=115200
```

Some older Nano bootloaders use 57600 baud:

```sh
make flash-nano PORT=/dev/ttyUSB0 BAUD=57600
```

The Nano build is still plain AVR C. The bootloader is used only for uploading.

## Clock assumptions

- ATmega88PA target defaults to 8 MHz. The actual fuse configuration must select a clock source and divider that produce 8 MHz.
- ATmega328P and Nano targets default to 16 MHz. For a standalone chip using the internal 8 MHz RC oscillator, build with `F_CPU=8000000UL` and configure fuses accordingly.
- Do not write fuse bytes without reading the existing values and checking the exact clock hardware.

## Display: two cascaded 74HC595

The 74HC595 nearest the MCU (U1):

| Output | Signal |
|---|---|
| Q0..Q6 | SEG_A..SEG_G |
| Q7 | unused |

The far 74HC595 (U2):

| Output | Signal |
|---|---|
| Q0..Q5 | DIG1..DIG6 |
| Q6 | LED_SELECT |
| Q7 | unused |

Connections:

- MCU MOSI -> U1 DS
- U1 Q7S -> U2 DS
- MCU SCK -> both SHCP/SRCLK
- MCU LATCH -> both STCP/RCLK
- MCU OE -> both OE pins (active LOW)
- Both MR pins tied HIGH
- Common ground and supply

The firmware sends the U2 byte first, then the U1 byte. Each update disables the outputs by setting OE HIGH, shifts 16 bits, pulses LATCH, and enables outputs by setting OE LOW. This prevents intermediate shift-register data from appearing on the display.

### Display configuration (`include/config.h`)

```c
#define DISPLAY_COMMON_ANODE  0u  /* 0 = common cathode, 1 = common anode */
#define DIGIT_SELECT_INVERTED 0u  /* 1 = digit-select signal is inverted externally */
#define DISPLAY_SLOT_MS       1u  /* duration of one digit/LED phase */
```

The segment polarity is derived from common-anode/common-cathode selection. Digit-select polarity is derived from the display type and can then be inverted independently with `DIGIT_SELECT_INVERTED`.

There are seven scan phases: six digits and one LED phase. At 1 ms per phase the full frame is 7 ms (about 143 Hz). At 2 ms it is 14 ms (about 71 Hz). 5 ms is not recommended because the frame rate falls to about 29 Hz. Increasing the slot duration does not increase the multiplex duty ratio; it only lowers the refresh rate.

### MCU pin mapping

| Function | AVR port | Arduino Nano pin |
|---|---|---|
| AD9833 FSYNC | PB2 | D10 |
| MOSI (AD9833 + 595 chain) | PB3 | D11 |
| SCK (AD9833 + 595 chain) | PB5 | D13 |
| 595 LATCH | PB1 | D9 |
| 595 OE (active LOW) | PB0 | D8 |
| Battery ADC | PC0 / ADC0 | A0 |
| Encoder A | PD2 / INT0 | D2 |
| Encoder B | PD3 / INT1 | D3 |
| STEP button | PD4 | D4 |
| POWER HOLD | PD6 | D6 |

AD9833 and 74HC595 share MOSI/SCK but use different chip-control signals. The firmware changes SPI mode for each device: mode 2 for AD9833 and mode 0 for 74HC595. SPI access is protected against ISR interleaving.

## Existing firmware behavior

- AD9833 output: 10 Hz ... 999999 Hz; default 1000 Hz.
- Encoder steps: 1, 20, 100, 1000, 10000 Hz; default 100 Hz.
- Six frequency digits plus five step LEDs, with a separate LED scan phase.
- STEP short press cycles the step. In normal mode a 1-<3 s press opens sweep setup; a press of 3 s or longer requests power-off.
- Sweep setup pages: low limit, high limit, one-way traversal time (100 ... 5000 ms in 100 ms increments). Setup times out after 10 s without activity.
- Sweep is triangular; DDS is updated from the 1 ms timebase. The display holds the last endpoint while sweeping and shows instantaneous frequency while paused. A short press pauses/resumes; a 2 s press exits sweep mode.
- Battery reading begins 500 ms after startup, is averaged over 10 samples, then updated every 10 s. Battery voltage is displayed during the first 3 s after power-up.
- At <=6.6 V the five step LEDs flash for 1 s every 60 s; at <=6.3 V they flash for 1 s every 10 s; at <=6.0 V POWER HOLD is driven low.

## Hardware checks before first power-up

1. Confirm the two 74HC595s are cascaded in the order described above and that OE is common and active LOW.
2. Confirm display common type and whether digit-select circuitry inverts the signal; set the two configuration macros accordingly.
3. Check LED current and 74HC595 per-output and total-package current limits. In particular, a digit-select output carries the sum of all simultaneously lit segment currents for that digit.
4. Confirm AD9833 module MCLK and set `AD9833_MCLK_HZ` accurately.
5. Verify battery divider voltage at ADC0 and calibrate `BATT_MV_NUMERATOR` against a multimeter.
6. Verify POWER HOLD polarity against the actual power-latch circuit.
7. Read and verify MCU fuses before programming. Firmware does not configure fuses.

This firmware has been ported at source level, but has not yet been compiled with the user's AVR toolchain or tested on the physical board.
