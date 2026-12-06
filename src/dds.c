#include <avr/io.h>
#include "config.h"
#include "dds.h"

#define AD9833_B28       0x2000u
#define AD9833_RESET     0x0100u
#define AD9833_FSELECT0  0x0000u

static void spi_write16(uint16_t word) {
    PORTB &= (uint8_t)~_BV(PB2); /* FSYNC low */
    SPDR = (uint8_t)(word >> 8);
    while (!(SPSR & _BV(SPIF))) { }
    SPDR = (uint8_t)word;
    while (!(SPSR & _BV(SPIF))) { }
    PORTB |= _BV(PB2);           /* FSYNC high */
}

void dds_init(void) {
    DDRB |= _BV(PB2) | _BV(PB3) | _BV(PB5);
    PORTB |= _BV(PB2);
    /* SPI master, mode 2, f_CPU/4. AD9833 accepts MSB-first data. */
    SPCR = _BV(SPE) | _BV(MSTR) | _BV(CPOL);
    SPSR = 0;
    spi_write16(AD9833_RESET | AD9833_B28);
    dds_set_frequency(FREQ_DEFAULT_HZ);
    spi_write16(AD9833_B28); /* release RESET */
}

void dds_set_frequency(uint32_t hz) {
    if (hz < FREQ_MIN_HZ) hz = FREQ_MIN_HZ;
    if (hz > FREQ_MAX_HZ) hz = FREQ_MAX_HZ;
    uint32_t tw = (uint32_t)(((uint64_t)hz * 268435456ULL + (AD9833_MCLK_HZ / 2UL)) / AD9833_MCLK_HZ);
    spi_write16(AD9833_B28 | 0x4000u | (uint16_t)(tw & 0x3FFFu));
    spi_write16(AD9833_B28 | 0x4000u | (uint16_t)((tw >> 14) & 0x3FFFu));
    spi_write16(AD9833_FSELECT0);
}
