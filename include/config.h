#ifndef CONFIG_H
#define CONFIG_H

#include <avr/io.h>
#include <stdint.h>

/* --------------------------------------------------------------------------
 * Clock and AD9833
 * -------------------------------------------------------------------------- */
#define F_CPU                 8000000UL   /* ATmega88 internal RC oscillator */
#define AD9833_MCLK_HZ        25000000UL  /* Change to the oscillator fitted on your module */

#define FREQ_MIN_HZ           10UL
#define FREQ_MAX_HZ           999999UL
#define FREQ_DEFAULT_HZ       1000UL
#define STEP_DEFAULT_HZ       100UL

/* --------------------------------------------------------------------------
 * Fixed peripheral pins -- do not reassign
 * -------------------------------------------------------------------------- */
#define PIN_AD9833_FSYNC      0x12u /* PB2 */
#define PIN_AD9833_MOSI       0x13u /* PB3, hardware SPI MOSI */
#define PIN_AD9833_SCK        0x15u /* PB5, hardware SPI SCK */
#define PIN_BATTERY_ADC       0x20u /* PC0 / ADC0 */
#define PIN_ENCODER_A         0x32u /* PD2 / INT0 */
#define PIN_ENCODER_B         0x33u /* PD3 / INT1 */
#define PIN_STEP_BUTTON       0x34u /* PD4 */
#define PIN_POWER_HOLD        0x36u /* PD6 */

/* Pin encoding: high nibble = port (1=B, 2=C, 3=D), low nibble = bit. */
#define PIN_PB0 0x10u
#define PIN_PB1 0x11u
#define PIN_PB2 0x12u
#define PIN_PB3 0x13u
#define PIN_PB4 0x14u
#define PIN_PB5 0x15u
#define PIN_PB6 0x16u
#define PIN_PB7 0x17u
#define PIN_PC0 0x20u
#define PIN_PC1 0x21u
#define PIN_PC2 0x22u
#define PIN_PC3 0x23u
#define PIN_PC4 0x24u
#define PIN_PC5 0x25u
#define PIN_PD0 0x30u
#define PIN_PD1 0x31u
#define PIN_PD2 0x32u
#define PIN_PD3 0x33u
#define PIN_PD4 0x34u
#define PIN_PD5 0x35u
#define PIN_PD6 0x36u
#define PIN_PD7 0x37u

/* --------------------------------------------------------------------------
 * Display pin assignment. Any permutation of these 14 free pins is allowed.
 * Default map is only a starting point for PCB routing.
 * -------------------------------------------------------------------------- */
#define PIN_SEG_A             PIN_PC1
#define PIN_SEG_B             PIN_PC2
#define PIN_SEG_C             PIN_PC5
#define PIN_SEG_D             PIN_PD0
#define PIN_SEG_E             PIN_PD1
#define PIN_SEG_F             PIN_PD5
#define PIN_SEG_G             PIN_PD7

#define PIN_DIG1              PIN_PB0
#define PIN_DIG2              PIN_PB1
#define PIN_DIG3              PIN_PB4
#define PIN_DIG4              PIN_PB6
#define PIN_DIG5              PIN_PB7
#define PIN_DIG6              PIN_PC3
#define PIN_LED_SELECT        PIN_PC4

/* 0 = common cathode, 1 = common anode. */
#define DISPLAY_COMMON_ANODE  0
/* Electrical active levels for segment and digit-select drivers. */
#define SEG_ACTIVE_LEVEL      (DISPLAY_COMMON_ANODE ? 0 : 1)
#define DIGIT_ACTIVE_LEVEL    (DISPLAY_COMMON_ANODE ? 0 : 1)

/* --------------------------------------------------------------------------
 * Battery measurement
 * Divider: 68k from battery+ to ADC0, 10k from ADC0 to GND.
 * Internal 1.1V reference has part-to-part tolerance: calibrate this constant
 * against a multimeter using the board's calibration trimmer.
 * Battery_mV = ADC_average * BATT_MV_NUMERATOR / BATT_MV_DENOMINATOR.
 * Nominal coefficient: 8387 / 1000 = 8.387 mV per ADC count.
 * -------------------------------------------------------------------------- */
#define BATTERY_VBG_MV        1100UL
#define BATTERY_R_TOP_OHM     68000UL
#define BATTERY_R_BOTTOM_OHM  10000UL
#define BATT_MV_NUMERATOR     8387UL /* Adjust after calibration */
#define BATT_MV_DENOMINATOR   1000UL
#define BATTERY_FIRST_DELAY_MS 500UL
#define BATTERY_SAMPLE_PERIOD_MS 10000UL
#define BATTERY_AVG_SAMPLES   10u
#define BATTERY_WARN1_MV      6600u
#define BATTERY_WARN2_MV      6300u
#define BATTERY_SHUTDOWN_MV   6000u
#define BATTERY_WARN1_PERIOD_MS 60000UL
#define BATTERY_WARN2_PERIOD_MS 10000UL
#define BATTERY_WARN_ON_MS    1000UL

/* --------------------------------------------------------------------------
 * User interface and sweep
 * -------------------------------------------------------------------------- */
#define DISPLAY_STARTUP_VOLTAGE_MS 3000UL
#define BUTTON_DEBOUNCE_MS    25u
#define BUTTON_MENU_MIN_MS    1000u
#define BUTTON_POWER_OFF_MS   3000u
#define MENU_TIMEOUT_MS       10000UL
#define SWEEP_TIME_DEFAULT_MS 1000u
#define SWEEP_TIME_MIN_MS     100u
#define SWEEP_TIME_MAX_MS     5000u
#define SWEEP_TIME_STEP_MS    100u
#define SWEEP_PAUSE_ON_MS     300u
#define SWEEP_PAUSE_OFF_MS    200u
#define SWEEP_EXIT_HOLD_MS    2000u

/* Initial sweep limits. They can be changed in the setup menu. */
#define SWEEP_LOW_DEFAULT_HZ  100UL
#define SWEEP_HIGH_DEFAULT_HZ 10000UL

/* Compile-time pin validation. Display may use only these 14 GPIOs. */
#define DISPLAY_PIN_ALLOWED(p) \
    ((p)==PIN_PB0 || (p)==PIN_PB1 || (p)==PIN_PB4 || (p)==PIN_PB6 || (p)==PIN_PB7 || \
     (p)==PIN_PC1 || (p)==PIN_PC2 || (p)==PIN_PC3 || (p)==PIN_PC4 || (p)==PIN_PC5 || \
     (p)==PIN_PD0 || (p)==PIN_PD1 || (p)==PIN_PD5 || (p)==PIN_PD7)

#define ASSERT_DISPLAY_PIN(p) _Static_assert(DISPLAY_PIN_ALLOWED(p), "Display pin conflicts with reserved/non-GPIO pin")
ASSERT_DISPLAY_PIN(PIN_SEG_A); ASSERT_DISPLAY_PIN(PIN_SEG_B); ASSERT_DISPLAY_PIN(PIN_SEG_C);
ASSERT_DISPLAY_PIN(PIN_SEG_D); ASSERT_DISPLAY_PIN(PIN_SEG_E); ASSERT_DISPLAY_PIN(PIN_SEG_F);
ASSERT_DISPLAY_PIN(PIN_SEG_G); ASSERT_DISPLAY_PIN(PIN_DIG1); ASSERT_DISPLAY_PIN(PIN_DIG2);
ASSERT_DISPLAY_PIN(PIN_DIG3); ASSERT_DISPLAY_PIN(PIN_DIG4); ASSERT_DISPLAY_PIN(PIN_DIG5);
ASSERT_DISPLAY_PIN(PIN_DIG6); ASSERT_DISPLAY_PIN(PIN_LED_SELECT);

#define ASSERT_DIFFERENT(a,b) _Static_assert((a)!=(b), "Duplicate display pin assignment")
#define CHECK_PIN_ROW(a) \
 ASSERT_DIFFERENT(a,PIN_SEG_A); ASSERT_DIFFERENT(a,PIN_SEG_B); ASSERT_DIFFERENT(a,PIN_SEG_C); \
 ASSERT_DIFFERENT(a,PIN_SEG_D); ASSERT_DIFFERENT(a,PIN_SEG_E); ASSERT_DIFFERENT(a,PIN_SEG_F); \
 ASSERT_DIFFERENT(a,PIN_SEG_G); ASSERT_DIFFERENT(a,PIN_DIG1); ASSERT_DIFFERENT(a,PIN_DIG2); \
 ASSERT_DIFFERENT(a,PIN_DIG3); ASSERT_DIFFERENT(a,PIN_DIG4); ASSERT_DIFFERENT(a,PIN_DIG5); \
 ASSERT_DIFFERENT(a,PIN_DIG6); ASSERT_DIFFERENT(a,PIN_LED_SELECT)
/* Pairwise checks are expanded below without comparing a pin to itself. */
ASSERT_DIFFERENT(PIN_SEG_A,PIN_SEG_B); ASSERT_DIFFERENT(PIN_SEG_A,PIN_SEG_C); ASSERT_DIFFERENT(PIN_SEG_A,PIN_SEG_D);
ASSERT_DIFFERENT(PIN_SEG_A,PIN_SEG_E); ASSERT_DIFFERENT(PIN_SEG_A,PIN_SEG_F); ASSERT_DIFFERENT(PIN_SEG_A,PIN_SEG_G);
ASSERT_DIFFERENT(PIN_SEG_A,PIN_DIG1); ASSERT_DIFFERENT(PIN_SEG_A,PIN_DIG2); ASSERT_DIFFERENT(PIN_SEG_A,PIN_DIG3);
ASSERT_DIFFERENT(PIN_SEG_A,PIN_DIG4); ASSERT_DIFFERENT(PIN_SEG_A,PIN_DIG5); ASSERT_DIFFERENT(PIN_SEG_A,PIN_DIG6); ASSERT_DIFFERENT(PIN_SEG_A,PIN_LED_SELECT);
#define CHECK_AGAINST(a, ...) /* documentation helper; checks listed explicitly in config below */
#define UNIQUE_ROW(a, b, c, d, e, f, g, h, i, j, k, l, m, n) \
 ASSERT_DIFFERENT(a,b); ASSERT_DIFFERENT(a,c); ASSERT_DIFFERENT(a,d); ASSERT_DIFFERENT(a,e); ASSERT_DIFFERENT(a,f); ASSERT_DIFFERENT(a,g); \
 ASSERT_DIFFERENT(a,h); ASSERT_DIFFERENT(a,i); ASSERT_DIFFERENT(a,j); ASSERT_DIFFERENT(a,k); ASSERT_DIFFERENT(a,l); ASSERT_DIFFERENT(a,m); ASSERT_DIFFERENT(a,n)
UNIQUE_ROW(PIN_SEG_B,PIN_SEG_C,PIN_SEG_D,PIN_SEG_E,PIN_SEG_F,PIN_SEG_G,PIN_DIG1,PIN_DIG2,PIN_DIG3,PIN_DIG4,PIN_DIG5,PIN_DIG6,PIN_LED_SELECT,PIN_SEG_A);
UNIQUE_ROW(PIN_SEG_C,PIN_SEG_D,PIN_SEG_E,PIN_SEG_F,PIN_SEG_G,PIN_DIG1,PIN_DIG2,PIN_DIG3,PIN_DIG4,PIN_DIG5,PIN_DIG6,PIN_LED_SELECT,PIN_SEG_A,PIN_SEG_B);
UNIQUE_ROW(PIN_SEG_D,PIN_SEG_E,PIN_SEG_F,PIN_SEG_G,PIN_DIG1,PIN_DIG2,PIN_DIG3,PIN_DIG4,PIN_DIG5,PIN_DIG6,PIN_LED_SELECT,PIN_SEG_A,PIN_SEG_B,PIN_SEG_C);
UNIQUE_ROW(PIN_SEG_E,PIN_SEG_F,PIN_SEG_G,PIN_DIG1,PIN_DIG2,PIN_DIG3,PIN_DIG4,PIN_DIG5,PIN_DIG6,PIN_LED_SELECT,PIN_SEG_A,PIN_SEG_B,PIN_SEG_C,PIN_SEG_D);
UNIQUE_ROW(PIN_SEG_F,PIN_SEG_G,PIN_DIG1,PIN_DIG2,PIN_DIG3,PIN_DIG4,PIN_DIG5,PIN_DIG6,PIN_LED_SELECT,PIN_SEG_A,PIN_SEG_B,PIN_SEG_C,PIN_SEG_D,PIN_SEG_E);
UNIQUE_ROW(PIN_SEG_G,PIN_DIG1,PIN_DIG2,PIN_DIG3,PIN_DIG4,PIN_DIG5,PIN_DIG6,PIN_LED_SELECT,PIN_SEG_A,PIN_SEG_B,PIN_SEG_C,PIN_SEG_D,PIN_SEG_E,PIN_SEG_F);
UNIQUE_ROW(PIN_DIG1,PIN_DIG2,PIN_DIG3,PIN_DIG4,PIN_DIG5,PIN_DIG6,PIN_LED_SELECT,PIN_SEG_A,PIN_SEG_B,PIN_SEG_C,PIN_SEG_D,PIN_SEG_E,PIN_SEG_F,PIN_SEG_G);
UNIQUE_ROW(PIN_DIG2,PIN_DIG3,PIN_DIG4,PIN_DIG5,PIN_DIG6,PIN_LED_SELECT,PIN_SEG_A,PIN_SEG_B,PIN_SEG_C,PIN_SEG_D,PIN_SEG_E,PIN_SEG_F,PIN_SEG_G,PIN_DIG1);
UNIQUE_ROW(PIN_DIG3,PIN_DIG4,PIN_DIG5,PIN_DIG6,PIN_LED_SELECT,PIN_SEG_A,PIN_SEG_B,PIN_SEG_C,PIN_SEG_D,PIN_SEG_E,PIN_SEG_F,PIN_SEG_G,PIN_DIG1,PIN_DIG2);
UNIQUE_ROW(PIN_DIG4,PIN_DIG5,PIN_DIG6,PIN_LED_SELECT,PIN_SEG_A,PIN_SEG_B,PIN_SEG_C,PIN_SEG_D,PIN_SEG_E,PIN_SEG_F,PIN_SEG_G,PIN_DIG1,PIN_DIG2,PIN_DIG3);
UNIQUE_ROW(PIN_DIG5,PIN_DIG6,PIN_LED_SELECT,PIN_SEG_A,PIN_SEG_B,PIN_SEG_C,PIN_SEG_D,PIN_SEG_E,PIN_SEG_F,PIN_SEG_G,PIN_DIG1,PIN_DIG2,PIN_DIG3,PIN_DIG4);
UNIQUE_ROW(PIN_DIG6,PIN_LED_SELECT,PIN_SEG_A,PIN_SEG_B,PIN_SEG_C,PIN_SEG_D,PIN_SEG_E,PIN_SEG_F,PIN_SEG_G,PIN_DIG1,PIN_DIG2,PIN_DIG3,PIN_DIG4,PIN_DIG5);
UNIQUE_ROW(PIN_LED_SELECT,PIN_SEG_A,PIN_SEG_B,PIN_SEG_C,PIN_SEG_D,PIN_SEG_E,PIN_SEG_F,PIN_SEG_G,PIN_DIG1,PIN_DIG2,PIN_DIG3,PIN_DIG4,PIN_DIG5,PIN_DIG6);

#endif
