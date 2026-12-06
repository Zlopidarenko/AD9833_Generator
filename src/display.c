#include <avr/interrupt.h>
#include "config.h"
#include "gpio.h"
#include "display.h"

static const uint8_t seg_pins[7] = { PIN_SEG_A, PIN_SEG_B, PIN_SEG_C, PIN_SEG_D, PIN_SEG_E, PIN_SEG_F, PIN_SEG_G };
static const uint8_t digit_pins[6] = { PIN_DIG1, PIN_DIG2, PIN_DIG3, PIN_DIG4, PIN_DIG5, PIN_DIG6 };
/* Bit 0=A ... bit 6=G. */
static const uint8_t glyph[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};
static volatile uint8_t digits[6] = {0,0,0,0,0,0};
static volatile uint8_t led_mask = 0x04;
static volatile uint8_t blank_display = 0;
static volatile uint8_t scan_phase = 0;

static void all_selects_off(void) {
    for (uint8_t i=0;i<6;i++) gpio_write(digit_pins[i], !DIGIT_ACTIVE_LEVEL);
    gpio_write(PIN_LED_SELECT, !DIGIT_ACTIVE_LEVEL);
}
static void write_segments(uint8_t pattern) {
    for (uint8_t i=0;i<7;i++) gpio_write(seg_pins[i], ((pattern >> i) & 1u) ? SEG_ACTIVE_LEVEL : !SEG_ACTIVE_LEVEL);
}

void display_init(void) {
    for (uint8_t i=0;i<7;i++) gpio_output(seg_pins[i]);
    for (uint8_t i=0;i<6;i++) gpio_output(digit_pins[i]);
    gpio_output(PIN_LED_SELECT);
    all_selects_off();
    write_segments(0);
}

void display_set_value(uint32_t value) {
    uint8_t local[6];
    for (int8_t i=5;i>=0;i--) { local[(uint8_t)i] = (uint8_t)(value % 10UL); value /= 10UL; }
    uint8_t sreg = SREG; cli();
    for (uint8_t i=0;i<6;i++) digits[i] = glyph[local[i]];
    SREG = sreg;
}
void display_set_leds(uint8_t mask) { uint8_t s=SREG; cli(); led_mask=mask & 0x1Fu; SREG=s; }
void display_set_blank(uint8_t blank) { uint8_t s=SREG; cli(); blank_display=blank; SREG=s; }

void display_timer_tick(void) {
    all_selects_off();
    if (blank_display) { write_segments(0); scan_phase=0; return; }
    if (scan_phase < 6) {
        write_segments(digits[scan_phase]);
        gpio_write(digit_pins[scan_phase], DIGIT_ACTIVE_LEVEL);
    } else {
        uint8_t p = 0;
        for (uint8_t i=0;i<5;i++) if (led_mask & (1u<<i)) p |= (1u<<i);
        write_segments(p);
        gpio_write(PIN_LED_SELECT, DIGIT_ACTIVE_LEVEL);
    }
    scan_phase++;
    if (scan_phase >= 7) scan_phase=0;
}
