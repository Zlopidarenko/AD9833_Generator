# AD9833 + ATmega88 frequency generator firmware

Firmware project for an ATmega88-based generator with an AD9833 DDS. The code is C11 for `avr-gcc`/`avr-libc`; it does not use Arduino or external display-driver ICs.

## Important hardware assumptions

- MCU: ATmega88 / ATmega88A / ATmega88PA with the same register/peripheral layout.
- CPU clock: internal calibrated 8 MHz RC oscillator (`F_CPU=8000000`).
- AD9833 module MCLK: 25 MHz by default. Verify the oscillator actually fitted to the module and change `AD9833_MCLK_HZ` in `include/config.h` if needed.
- AD9833 uses hardware SPI: PB3/MOSI, PB5/SCK, PB2/FSYNC.
- Battery divider: 68 kΩ from battery positive to ADC0, 10 kΩ from ADC0 to ground.
- Battery measurement uses the internal nominal 1.1 V reference. Its tolerance is significant; calibrate `BATT_MV_NUMERATOR` in `include/config.h` against a multimeter. The divider and reference must be checked on the assembled board before relying on low-voltage shutdown.
- STEP button is PD4, encoder A/B are PD2/PD3, POWER HOLD is PD6.
- RESET remains enabled. Do not program the RSTDISBL fuse.
- PB6/PB7 are used as GPIO in the default display map; therefore the MCU must use the internal RC clock, not an external crystal on PB6/PB7.

## Display pin mapping

All 14 display signals can be reassigned in `include/config.h`:

- `PIN_SEG_A` ... `PIN_SEG_G`
- `PIN_DIG1` ... `PIN_DIG6`
- `PIN_LED_SELECT`

The permitted GPIO set is PB0, PB1, PB4, PB6, PB7, PC1-PC5, PD0, PD1, PD5, PD7. SPI, ADC0, encoder, STEP, POWER HOLD and RESET are reserved. Compile-time assertions reject reserved pins and duplicate display assignments. The default map is only a starting point; edit it to match PCB routing.

Set `DISPLAY_COMMON_ANODE` to `1` for common-anode displays or `0` for common-cathode displays. If external transistor drivers invert the digit-select polarity, adjust `DIGIT_ACTIVE_LEVEL` accordingly. The segment and digit drive levels assume the electrical interface follows these macros.

## Build on Gentoo / Linux

Install the AVR toolchain (package names can vary by Gentoo profile):

```sh
emerge --ask dev-embedded/avr-gcc dev-embedded/avr-libc dev-embedded/avrdude
```

Build:

```sh
./build.sh
```

or simply:

```sh
make
```

The resulting files are `build/generator.elf` and `build/generator.hex`.

In VSCode, open this directory and run **Terminal → Run Build Task** (or `Ctrl+Shift+B`).

## Programming

The optional `make flash` target uses USBasp and the ATmega88 device selection. Change the programmer in the Makefile if your programmer differs. Do not write fuse bytes blindly: first read the current fuses and confirm the exact ATmega88 variant and clock configuration.

For an 8 MHz internal RC clock, select the internal calibrated RC oscillator with the appropriate CKSEL/SUT settings for the exact chip variant, and keep SPIEN and RSTDISBL in their enabled states. Fuse bit values are intentionally not hard-coded here because they differ in representation between programmers and should be verified against the exact MCU datasheet and board requirements.

## Firmware behavior implemented

- Output frequency 10 Hz ... 999999 Hz; default 1000 Hz.
- Encoder steps: 1, 20, 100, 1000, 10000 Hz; default 100 Hz.
- Six multiplexed frequency digits and a seventh multiplex phase for five step LEDs.
- STEP short press cycles the step. In normal mode a 1-<3 s press opens sweep setup; a press of 3 s or longer requests power-off.
- Sweep setup pages: low limit, high limit, one-way traversal time (100 ... 5000 ms in 100 ms increments). Setup times out after 10 s without activity.
- Sweep is triangular; the DDS is updated from the 1 ms timebase. The display holds the last endpoint while sweeping and shows the instantaneous frequency while paused. A short press pauses/resumes; a 2 s press exits sweep mode.
- Battery reading begins 500 ms after startup, is averaged over 10 samples, then updated every 10 s. The voltage is displayed during the first 3 s after power-up.
- At <=6.6 V the five step LEDs flash for 1 s every 60 s; at <=6.3 V they flash for 1 s every 10 s; at <=6.0 V POWER HOLD is driven low.

## Calibration and first power-up checklist

1. Before inserting the MCU or enabling the power latch, verify the display common type and all pin assignments against the schematic.
2. Confirm AD9833 MCLK and set `AD9833_MCLK_HZ` accurately; DDS frequency accuracy follows this clock.
3. Verify the battery divider voltage at ADC0 at 8.4 V battery input; it must remain below the internal reference under worst-case resistor/reference tolerances.
4. Measure actual battery voltage and displayed millivolts, then adjust `BATT_MV_NUMERATOR` in `config.h` and rebuild.
5. Test the 6.6/6.3/6.0 V thresholds using a current-limited bench supply before connecting the battery pack.
6. Verify POWER HOLD polarity against the actual latch circuit. Firmware drives PD6 high to hold power and low to turn it off.

## Current limitations to verify on the actual board

This is a first complete firmware baseline based on the agreed functional specification. The display's electrical polarity and any transistor inversion, encoder direction, AD9833 module clock, battery calibration, and power-latch polarity are board-dependent and must be checked on hardware. The project has not been validated on your specific PCB.
