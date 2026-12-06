#ifndef DISPLAY_H
#define DISPLAY_H
#include <stdint.h>
void display_init(void);
void display_set_value(uint32_t value);
void display_set_leds(uint8_t mask);
void display_set_blank(uint8_t blank);
void display_timer_tick(void);
#endif
