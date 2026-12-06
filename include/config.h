#ifndef CONFIG_H
#define CONFIG_H

#include <avr/io.h>
#include <stdint.h>

#if !defined(__AVR_ATmega88PA__) && !defined(__AVR_ATmega328P__)
#error "Supported MCUs: ATmega88PA and ATmega328P"
#endif

#ifndef F_CPU
#error "F_CPU must be supplied by the Makefile"
#endif

/* --------------------------------------------------------------------------
 * Clock and AD9833
 * -------------------------------------------------------------------------- */
#define AD9833_MCLK_HZ             25000000UL /* Set to the actual module MCLK */
#define FREQ_MIN_HZ                10UL
#define FREQ_MAX_HZ                999999UL
#define FREQ_DEFAULT_HZ            1000UL
#define STEP_DEFAULT_HZ            100UL

/* --------------------------------------------------------------------------
 * Fixed MCU signals. Pin encoding: high nibble = port, low nibble = bit.
 * These port/bit assignments are identical on ATmega88PA and ATmega328P.
 * -------------------------------------------------------------------------- */
#define PIN_PB0                    0x10u
#define PIN_PB1                    0x11u
#define PIN_PB2                    0x12u
#define PIN_PB3                    0x13u
#define PIN_PB4                    0x14u
#define PIN_PB5                    0x15u
#define PIN_PB6                    0x16u
#define PIN_PB7                    0x17u
#define PIN_PC0                    0x20u
#define PIN_PC1                    0x21u
#define PIN_PC2                    0x22u
#define PIN_PC3                    0x23u
#define PIN_PC4                    0x24u
#define PIN_PC5                    0x25u
#define PIN_PD0                    0x30u
#define PIN_PD1                    0x31u
#define PIN_PD2                    0x32u
#define PIN_PD3                    0x33u
#define PIN_PD4                    0x34u
#define PIN_PD5                    0x35u
#define PIN_PD6                    0x36u
#define PIN_PD7                    0x37u

/* --------------------------------------------------------------------------
 * Fixed MCU signals
 *
 * Обозначения:
 *   PBx / PCx / PDx — порт микроконтроллера AVR.
 *   Nano Dx         — контакт платы Arduino Nano.
 *   DIP-28 pin      — физический вывод ATmega88PA-PU / ATmega328P.
 *
 * Расположение портов у ATmega88PA и ATmega328P в корпусе DIP-28
 * для используемых здесь сигналов одинаковое.
 * -------------------------------------------------------------------------- */

/* AD9833 — аппаратный SPI */
#define PIN_AD9833_FSYNC           PIN_PB2  /* Nano D10 / DIP-28 pin 16 */
#define PIN_AD9833_MOSI            PIN_PB3  /* Nano D11 / DIP-28 pin 17 */
#define PIN_AD9833_SCK             PIN_PB5  /* Nano D13 / DIP-28 pin 19 */

/* Два каскадных 74HC595 */
#define PIN_595_LATCH              PIN_PB1  /* Nano D9  / DIP-28 pin 15 */
#define PIN_595_OE                 PIN_PB0  /* Nano D8  / DIP-28 pin 14, active LOW */

/* Измерение напряжения аккумулятора */
#define PIN_BATTERY_ADC            PIN_PC0  /* Nano A0  / DIP-28 pin 23, ADC0 */

/* Энкодер */
#define PIN_ENCODER_A              PIN_PD2  /* Nano D2  / DIP-28 pin 4, INT0 */
#define PIN_ENCODER_B              PIN_PD3  /* Nano D3  / DIP-28 pin 5, INT1 */

/* Кнопка STEP */
#define PIN_STEP_BUTTON            PIN_PD4  /* Nano D4  / DIP-28 pin 6 */

/* Управление питанием */
#define PIN_POWER_HOLD             PIN_PD6  /* Nano D6  / DIP-28 pin 12 */

/* --------------------------------------------------------------------------
 * Display topology — actual PCB routing
 * --------------------------------------------------------------------------
 * U1 (nearest MCU, SER from MCU):
 *   Q0 unused; Q1 = common cathodes of step LEDs;
 *   Q2 = DIG0; Q3 = DIG1; Q4 = DIG2; Q5 = DIG5;
 *   Q6 = DIG4; Q7 = DIG3; QH' -> U2 SER.
 *
 * U2 (far register, SER from U1 QH'):
 *   Q0 unused; Q1 = SEG_E / LED2; Q2 = SEG_D / LED0;
 *   Q3 = SEG_G; Q4 = SEG_C; Q5 = SEG_F / LED3;
 *   Q6 = SEG_A / LED1; Q7 = SEG_B / LED4; QH' unused.
 *
 * Both chips share SRCLK, RCLK and OE. SRCLR is not connected on PCB.
 * OE is active LOW: HIGH disables outputs during shift/latch.
 * Display is common-cathode; segment anodes are active HIGH and digit
 * cathodes are active LOW. Step LED anodes share selected U2 outputs.
 * -------------------------------------------------------------------------- */
#define DISPLAY_COMMON_ANODE       0u
#define DIGIT_SELECT_INVERTED      0u

/* Multiplex slot per phase. 1 ms gives 7 ms/frame ~= 143 Hz (recommended).
 * 2 ms gives 14 ms/frame ~= 71 Hz. Avoid 5 ms (about 29 Hz).
 */
#define DISPLAY_SLOT_MS            1u

#if (DISPLAY_COMMON_ANODE != 0u) && (DISPLAY_COMMON_ANODE != 1u)
#error "DISPLAY_COMMON_ANODE must be 0 or 1"
#endif
#if (DIGIT_SELECT_INVERTED != 0u) && (DIGIT_SELECT_INVERTED != 1u)
#error "DIGIT_SELECT_INVERTED must be 0 or 1"
#endif
#if (DISPLAY_SLOT_MS < 1u) || (DISPLAY_SLOT_MS > 10u)
#error "DISPLAY_SLOT_MS must be in range 1..10 ms"
#endif

#define SEG_ACTIVE_LEVEL           (DISPLAY_COMMON_ANODE ? 0u : 1u)
#define DIGIT_ACTIVE_LEVEL         ((DISPLAY_COMMON_ANODE ? 1u : 0u) ^ DIGIT_SELECT_INVERTED)

/* --------------------------------------------------------------------------
 * Battery measurement
 * Divider: 68k from battery+ to ADC0, 10k from ADC0 to GND.
 * Calibrate BATT_MV_NUMERATOR against a multimeter on the assembled board.
 * -------------------------------------------------------------------------- */
#define BATTERY_VBG_MV             1100UL
#define BATTERY_R_TOP_OHM          68000UL
#define BATTERY_R_BOTTOM_OHM       10000UL
#define BATT_MV_NUMERATOR          8387UL
#define BATT_MV_DENOMINATOR        1000UL
#define BATTERY_FIRST_DELAY_MS     500UL
#define BATTERY_SAMPLE_PERIOD_MS   10000UL
#define BATTERY_AVG_SAMPLES        10u
#define BATTERY_WARN1_MV            6600u
#define BATTERY_WARN2_MV            6300u
#define BATTERY_SHUTDOWN_MV         6000u
#define BATTERY_WARN1_PERIOD_MS    60000UL
#define BATTERY_WARN2_PERIOD_MS    10000UL
#define BATTERY_WARN_ON_MS          1000UL

/* --------------------------------------------------------------------------
 * User interface and sweep
 * -------------------------------------------------------------------------- */
#define DISPLAY_STARTUP_VOLTAGE_MS 3000UL
#define BUTTON_DEBOUNCE_MS          25u
#define BUTTON_MENU_MIN_MS        1000u
#define BUTTON_POWER_OFF_MS       3000u
#define MENU_TIMEOUT_MS           10000UL
#define SWEEP_TIME_DEFAULT_MS     1000u
#define SWEEP_TIME_MIN_MS          100u
#define SWEEP_TIME_MAX_MS         5000u
#define SWEEP_TIME_STEP_MS         100u
#define SWEEP_PAUSE_ON_MS          300u
#define SWEEP_PAUSE_OFF_MS         200u
#define SWEEP_EXIT_HOLD_MS        2000u
#define SWEEP_LOW_DEFAULT_HZ       100UL
#define SWEEP_HIGH_DEFAULT_HZ    10000UL

#endif
