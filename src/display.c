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

/* U1 is the register nearest the MCU and controls common cathodes.
 * Logical select bits: 0..5 = DIG0..DIG5, bit 6 = step-LED common cathode.
 * Physical U1 mapping:
 *   Q1=LED common, Q2=DIG0, Q3=DIG1, Q4=DIG2,
 *   Q5=DIG5, Q6=DIG4, Q7=DIG3. Q0 unused.
 */
static uint8_t select_output(uint8_t logical_selects)
{
    const uint8_t active = DIGIT_ACTIVE_LEVEL ? 1u : 0u;
    uint8_t out = active ? 0x00u : 0xFFu; /* all outputs inactive */
    static const uint8_t digit_q[6] = {
        _BV(2), _BV(3), _BV(4), _BV(7), _BV(6), _BV(5)
    };

    for (uint8_t i = 0; i < 6u; ++i) {
        if ((logical_selects & (uint8_t)(1u << i)) != 0u) {
            if (active != 0u) out |= digit_q[i];
            else              out &= (uint8_t)~digit_q[i];
        }
    }

    /* U1 Q1 is the common cathode of all five step LEDs. */
    if ((logical_selects & 0x40u) != 0u) {
        if (active != 0u) out |= _BV(1);
        else              out &= (uint8_t)~_BV(1);
    }
    return out;
}

/* U2 physical mapping:
 * Q1=E/LED2, Q2=D/LED0, Q3=G, Q4=C,
 * Q5=F/LED3, Q6=A/LED1, Q7=B/LED4. Q0 unused.
 * Logical pattern bits 0..6 are A..G. LED mask bits 0..4 are LED0..LED4.
 */
static uint8_t segment_output(uint8_t logical_pattern)
{
    static const uint8_t segment_q[7] = {
        _BV(6), _BV(7), _BV(4), _BV(2), _BV(1), _BV(5), _BV(3)
    };
    uint8_t out = (SEG_ACTIVE_LEVEL != 0u) ? 0x00u : 0xFFu;

    for (uint8_t i = 0; i < 7u; ++i) {
        if ((logical_pattern & (uint8_t)(1u << i)) != 0u) {
            if (SEG_ACTIVE_LEVEL != 0u) out |= segment_q[i];
            else                        out &= (uint8_t)~segment_q[i];
        }
    }
    return out;
}

static uint8_t led_output(uint8_t logical_leds)
{
    /* LEDs share the segment outputs; their anodes are active HIGH. */
    static const uint8_t led_q[5] = {
        _BV(2), _BV(6), _BV(1), _BV(5), _BV(7)
    };
    uint8_t out = 0u;
    for (uint8_t i = 0; i < 5u; ++i) {
        if ((logical_leds & (uint8_t)(1u << i)) != 0u) out |= led_q[i];
    }
    return out;
}

static void write_595(uint8_t selects, uint8_t segments)
{
    /* OE is active LOW: blank both registers while shifting and latching. */
    gpio_write(PIN_595_OE, 1u);
    gpio_write(PIN_595_LATCH, 0u);

    spi_mode_595();
    /* Cascade order: send far register U2 first, then near register U1. */
    spi_send(segments);
    spi_send(select_output(selects));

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
        write_595(0u, segment_output(0u));
    } else if (scan_phase < 6u) {
        write_595((uint8_t)(1u << scan_phase), digits[scan_phase]);
    } else {
        write_595(0x40u, led_output(led_mask));
    }

    ++scan_phase;
    if (scan_phase >= 7u) scan_phase = 0u;
}
