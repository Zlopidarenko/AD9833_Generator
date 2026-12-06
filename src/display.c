#include <avr/interrupt.h>
#include "config.h"
#include "gpio.h"
#include "display.h"

/* Bit 0=A ... bit 6=G. Logical 1 means segment/LED is lit. */
static const uint8_t glyph[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66,
    0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

static volatile uint8_t digits[6] = {0,0,0,0,0,0};
static volatile uint8_t led_mask = 0x04;
static volatile uint8_t blank_display = 0;
static volatile uint8_t scan_phase = 0;
static volatile uint8_t slot_elapsed_ms = 0;

static void spi_mode_595(void)
{
    /* 74HC595 shifts on rising SCK: SPI mode 0, MSB first. */
    SPCR = _BV(SPE) | _BV(MSTR);
    SPSR = 0;
}

static void spi_send(uint8_t value)
{
    SPDR = value;
    while ((SPSR & _BV(SPIF)) == 0u) { }
}

static uint8_t segment_output(uint8_t logical_pattern)
{
    logical_pattern &= 0x7Fu;
    if (SEG_ACTIVE_LEVEL != 0u) return logical_pattern;
    return (uint8_t)(~logical_pattern) & 0x7Fu;
}

static uint8_t select_output(uint8_t logical_selects)
{
    logical_selects &= 0x7Fu; /* six digits + LED select */
    if (DIGIT_ACTIVE_LEVEL != 0u) return logical_selects;
    return (uint8_t)(~logical_selects) & 0x7Fu;
}

static void write_595(uint8_t selects, uint8_t segments)
{
    /* OE is active LOW: disable outputs during the entire update. */
    gpio_write(PIN_595_OE, 1u);
    gpio_write(PIN_595_LATCH, 0u);

    spi_mode_595();
    /* First byte goes to the far register (U2), second to U1. */
    spi_send(select_output(selects));
    spi_send(segment_output(segments));

    gpio_write(PIN_595_LATCH, 1u);
    gpio_write(PIN_595_LATCH, 0u);
    gpio_write(PIN_595_OE, 0u);
}

void display_init(void)
{
    gpio_write(PIN_595_OE, 1u);
    gpio_output(PIN_595_OE); /* active HIGH = outputs disabled */
    gpio_write(PIN_595_LATCH, 0u);
    gpio_output(PIN_595_LATCH);
    /* First valid frame is shifted after DDS has configured hardware SPI pins. */
}

void display_set_value(uint32_t value)
{
    uint8_t local[6];
    for (int8_t i = 5; i >= 0; --i) {
        local[(uint8_t)i] = (uint8_t)(value % 10UL);
        value /= 10UL;
    }

    uint8_t sreg = SREG;
    cli();
    for (uint8_t i = 0; i < 6u; ++i) digits[i] = glyph[local[i]];
    SREG = sreg;
}

void display_set_leds(uint8_t mask)
{
    uint8_t sreg = SREG;
    cli();
    led_mask = mask & 0x1Fu;
    SREG = sreg;
}

void display_set_blank(uint8_t blank)
{
    uint8_t sreg = SREG;
    cli();
    blank_display = (blank != 0u) ? 1u : 0u;
    SREG = sreg;
}

void display_timer_tick(void)
{
    ++slot_elapsed_ms;
    if (slot_elapsed_ms < DISPLAY_SLOT_MS) return;
    slot_elapsed_ms = 0u;

    if (blank_display != 0u) {
        write_595(0u, 0u);
    } else if (scan_phase < 6u) {
        write_595((uint8_t)(1u << scan_phase), digits[scan_phase]);
    } else {
        write_595(0x40u, led_mask);
    }

    ++scan_phase;
    if (scan_phase >= 7u) scan_phase = 0u;
}
