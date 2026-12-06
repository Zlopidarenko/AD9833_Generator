#ifndef GPIO_H
#define GPIO_H
#include <avr/io.h>
#include <stdint.h>
#include "config.h"

static inline volatile uint8_t *gpio_port(uint8_t p) {
    switch (p >> 4) { case 1: return &PORTB; case 2: return &PORTC; default: return &PORTD; }
}
static inline volatile uint8_t *gpio_ddr(uint8_t p) {
    switch (p >> 4) { case 1: return &DDRB; case 2: return &DDRC; default: return &DDRD; }
}
static inline volatile uint8_t *gpio_pinreg(uint8_t p) {
    switch (p >> 4) { case 1: return &PINB; case 2: return &PINC; default: return &PIND; }
}
static inline void gpio_output(uint8_t p) { *gpio_ddr(p) |= (uint8_t)(1u << (p & 7u)); }
static inline void gpio_input_pullup(uint8_t p) {
    *gpio_ddr(p) &= (uint8_t)~(1u << (p & 7u));
    *gpio_port(p) |= (uint8_t)(1u << (p & 7u));
}
static inline void gpio_write(uint8_t p, uint8_t v) {
    if (v) *gpio_port(p) |= (uint8_t)(1u << (p & 7u));
    else   *gpio_port(p) &= (uint8_t)~(1u << (p & 7u));
}
static inline uint8_t gpio_read(uint8_t p) { return ((*gpio_pinreg(p) >> (p & 7u)) & 1u); }
#endif
