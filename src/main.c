#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdint.h>
#include "config.h"
#include "gpio.h"
#include "dds.h"
#include "display.h"

#define MODE_NORMAL 0u
#define MODE_MENU   1u
#define MODE_SWEEP  2u

static volatile uint32_t g_ms = 0;
static volatile int16_t encoder_delta = 0;
static volatile uint8_t encoder_prev = 0;
static const uint32_t step_table[5] = { 1UL, 20UL, 100UL, 1000UL, 10000UL };

static uint8_t mode = MODE_NORMAL;
static uint8_t step_index = 2;
static uint32_t frequency_hz = FREQ_DEFAULT_HZ;
static uint32_t menu_low_hz = SWEEP_LOW_DEFAULT_HZ;
static uint32_t menu_high_hz = SWEEP_HIGH_DEFAULT_HZ;
static uint16_t menu_sweep_ms = SWEEP_TIME_DEFAULT_MS;
static uint8_t menu_page = 0;
static uint32_t menu_last_activity = 0;

static uint8_t button_stable = 1;
static uint8_t button_last_raw = 1;
static uint32_t button_change_ms = 0;
static uint32_t button_down_ms = 0;
static uint8_t button_pressed = 0;

static uint8_t sweep_paused = 0;
static uint8_t sweep_direction_up = 1;
static uint32_t sweep_start_ms = 0;
static uint32_t sweep_last_update_ms = 0;
static uint32_t sweep_display_endpoint = 0;
static uint32_t sweep_current_hz = FREQ_DEFAULT_HZ;
static uint32_t pause_blink_start = 0;
static uint32_t sweep_pause_started_ms = 0;

static uint16_t battery_samples[BATTERY_AVG_SAMPLES];
static uint8_t battery_index = 0;
static uint32_t battery_sum = 0;
static uint16_t battery_average_adc = 0;
static uint16_t battery_mv = 0;
static uint8_t battery_initialized = 0;
static uint32_t battery_next_sample_ms = BATTERY_FIRST_DELAY_MS;
static uint32_t startup_voltage_until_ms = DISPLAY_STARTUP_VOLTAGE_MS;
static uint32_t warning_next_ms = 0;
static uint32_t warning_on_until_ms = 0;
static uint8_t warning_active = 0;
static uint8_t warning_period_mode = 0;

ISR(TIMER0_COMPA_vect) {
    ++g_ms;
    display_timer_tick();
}

static inline uint32_t millis_now(void) {
    uint32_t v; uint8_t s=SREG; cli(); v=g_ms; SREG=s; return v;
}

static void timer_init(void) {
    TCCR0A = _BV(WGM01);
    TCCR0B = _BV(CS01) | _BV(CS00); /* /64 */
    OCR0A = (uint8_t)((F_CPU / 64UL / 1000UL) - 1UL); /* 1 kHz for 8/16 MHz */
    TIMSK0 = _BV(OCIE0A);
}

static void encoder_init(void) {
    gpio_input_pullup(PIN_ENCODER_A);
    gpio_input_pullup(PIN_ENCODER_B);
    uint8_t a=gpio_read(PIN_ENCODER_A), b=gpio_read(PIN_ENCODER_B);
    encoder_prev = (uint8_t)((a<<1)|b);
    EICRA = _BV(ISC00) | _BV(ISC10); /* any logical change on INT0/INT1 */
    EIFR = _BV(INTF0) | _BV(INTF1);
    EIMSK = _BV(INT0) | _BV(INT1);
}

static void encoder_update_isr(void) {
    static const int8_t transition[16] = { 0,-1, 1, 0, 1, 0, 0,-1, -1,0,0,1, 0,1,-1,0 };
    uint8_t now=(uint8_t)((gpio_read(PIN_ENCODER_A)<<1)|gpio_read(PIN_ENCODER_B));
    uint8_t idx=(uint8_t)((encoder_prev<<2)|now);
    int8_t d=transition[idx];
    encoder_prev=now;
    if (d) {
        static int8_t accum=0;
        accum += d;
        if (accum >= 4) { ++encoder_delta; accum=0; }
        else if (accum <= -4) { --encoder_delta; accum=0; }
    }
}
ISR(INT0_vect) { encoder_update_isr(); }
ISR(INT1_vect) { encoder_update_isr(); }

static int16_t take_encoder_delta(void) {
    int16_t d; uint8_t s=SREG; cli(); d=encoder_delta; encoder_delta=0; SREG=s; return d;
}

static uint16_t adc_read_battery(void) {
    ADMUX = _BV(REFS1) | _BV(REFS0) | 0; /* internal 1.1 V reference, ADC0 */
    ADCSRA = _BV(ADEN) | _BV(ADPS2) | _BV(ADPS1) | _BV(ADPS0); /* prescaler 128: 62.5/125 kHz */
    _delay_ms(2); /* reference settling */
    ADCSRA |= _BV(ADSC);
    while (ADCSRA & _BV(ADSC)) { }
    (void)ADC;
    ADCSRA |= _BV(ADSC);
    while (ADCSRA & _BV(ADSC)) { }
    return ADC;
}

static void battery_take_sample(uint32_t now) {
    uint16_t raw=adc_read_battery();
    if (!battery_initialized) {
        battery_sum=(uint32_t)raw * BATTERY_AVG_SAMPLES;
        for (uint8_t i=0;i<BATTERY_AVG_SAMPLES;i++) battery_samples[i]=raw;
        battery_index=0;
        battery_initialized=1;
    } else {
        battery_sum -= battery_samples[battery_index];
        battery_samples[battery_index]=raw;
        battery_sum += raw;
        battery_index++;
        if (battery_index >= BATTERY_AVG_SAMPLES) battery_index=0;
    }
    battery_average_adc=(uint16_t)(battery_sum / BATTERY_AVG_SAMPLES);
    battery_mv=(uint16_t)(((uint32_t)battery_average_adc * BATT_MV_NUMERATOR) / BATT_MV_DENOMINATOR);
    battery_next_sample_ms=now + BATTERY_SAMPLE_PERIOD_MS;
}

static uint8_t step_led_mask(void) { return (uint8_t)(1u << step_index); }

static void power_off(void) {
    gpio_write(PIN_POWER_HOLD, 0);
    cli();
    for (;;) { }
}

static void enter_menu(uint32_t now) {
    mode=MODE_MENU; menu_page=0; menu_last_activity=now;
    display_set_value(menu_low_hz);
    display_set_leds(step_led_mask());
}

static void sweep_start(uint32_t now) {
    if (menu_low_hz >= menu_high_hz) {
        if (menu_high_hz < FREQ_MAX_HZ) menu_high_hz=menu_low_hz+1;
        else menu_low_hz=menu_high_hz-1;
    }
    if (menu_low_hz < FREQ_MIN_HZ) menu_low_hz=FREQ_MIN_HZ;
    if (menu_high_hz > FREQ_MAX_HZ) menu_high_hz=FREQ_MAX_HZ;
    mode=MODE_SWEEP; sweep_paused=0; sweep_direction_up=1;
    sweep_current_hz=menu_low_hz; frequency_hz=sweep_current_hz;
    sweep_start_ms=now; sweep_last_update_ms=now; sweep_display_endpoint=menu_low_hz;
    dds_set_frequency(frequency_hz);
    display_set_value(sweep_display_endpoint);
    display_set_leds(step_led_mask());
}

static void handle_button_event(uint32_t duration, uint32_t now) {
    if (mode==MODE_NORMAL) {
        if (duration < BUTTON_MENU_MIN_MS) {
            step_index=(uint8_t)((step_index+1u)%5u);
            display_set_leds(step_led_mask());
        } else if (duration < BUTTON_POWER_OFF_MS) {
            enter_menu(now);
        } else {
            power_off();
        }
    } else if (mode==MODE_MENU) {
        if (duration < BUTTON_MENU_MIN_MS) {
            menu_page++;
            if (menu_page > 2) menu_page=2;
            menu_last_activity=now;
            if (menu_page==0) display_set_value(menu_low_hz);
            else if (menu_page==1) display_set_value(menu_high_hz);
            else display_set_value(menu_sweep_ms);
        } else if (menu_page==2) {
            sweep_start(now);
        }
    } else { /* sweep */
        if (duration >= SWEEP_EXIT_HOLD_MS) {
            mode=MODE_NORMAL; sweep_paused=0; frequency_hz=sweep_current_hz;
            dds_set_frequency(frequency_hz);
            display_set_value(frequency_hz);
            display_set_leds(step_led_mask());
        } else {
            sweep_paused=(uint8_t)!sweep_paused;
            if (sweep_paused) {
                pause_blink_start=now;
                sweep_pause_started_ms=now;
                display_set_value(sweep_current_hz);
            } else {
                /* Freeze the sweep phase while paused; resume from the same point. */
                sweep_start_ms += now - sweep_pause_started_ms;
                sweep_last_update_ms=now;
                display_set_value(sweep_display_endpoint);
            }
        }
    }
}

static void button_poll(uint32_t now) {
    uint8_t raw=gpio_read(PIN_STEP_BUTTON);
    if (raw != button_last_raw) { button_last_raw=raw; button_change_ms=now; }
    if ((uint32_t)(now-button_change_ms) >= BUTTON_DEBOUNCE_MS && raw != button_stable) {
        button_stable=raw;
        if (button_stable==0) { button_pressed=1; button_down_ms=now; }
        else if (button_pressed) {
            button_pressed=0;
            handle_button_event(now-button_down_ms, now);
        }
    }
}

static void process_encoder(uint32_t now) {
    int16_t d=take_encoder_delta();
    if (!d) return;
    if (mode==MODE_NORMAL) {
        int32_t f=(int32_t)frequency_hz + (int32_t)d*(int32_t)step_table[step_index];
        if (f < (int32_t)FREQ_MIN_HZ) f=FREQ_MIN_HZ;
        if (f > (int32_t)FREQ_MAX_HZ) f=FREQ_MAX_HZ;
        frequency_hz=(uint32_t)f;
        dds_set_frequency(frequency_hz);
        if (now >= startup_voltage_until_ms) display_set_value(frequency_hz);
    } else if (mode==MODE_MENU) {
        menu_last_activity=now;
        if (menu_page==0 || menu_page==1) {
            uint32_t *target=(menu_page==0)?&menu_low_hz:&menu_high_hz;
            int64_t f=(int64_t)*target + (int64_t)d*(int64_t)step_table[step_index];
            if (f < FREQ_MIN_HZ) f=FREQ_MIN_HZ;
            if (f > FREQ_MAX_HZ) f=FREQ_MAX_HZ;
            *target=(uint32_t)f;
            display_set_value(*target);
        } else {
            int32_t t=(int32_t)menu_sweep_ms + (int32_t)d*SWEEP_TIME_STEP_MS;
            if (t < SWEEP_TIME_MIN_MS) t=SWEEP_TIME_MIN_MS;
            if (t > SWEEP_TIME_MAX_MS) t=SWEEP_TIME_MAX_MS;
            menu_sweep_ms=(uint16_t)t;
            display_set_value(menu_sweep_ms);
        }
    }
}

static void sweep_update(uint32_t now) {
    if (mode!=MODE_SWEEP || sweep_paused) return;
    if (now==sweep_last_update_ms) return;
    sweep_last_update_ms=now;
    uint32_t elapsed=now-sweep_start_ms;
    uint32_t t=menu_sweep_ms;
    if (elapsed >= t) {
        uint32_t periods=elapsed/t;
        if (periods & 1u) sweep_direction_up=0; else sweep_direction_up=1;
        sweep_start_ms += periods*t;
        elapsed=now-sweep_start_ms;
        /* Exact endpoint when a traversal just completed. */
        if (elapsed==0) {
            if (sweep_direction_up) { sweep_current_hz=menu_low_hz; sweep_display_endpoint=menu_low_hz; }
            else { sweep_current_hz=menu_high_hz; sweep_display_endpoint=menu_high_hz; }
            dds_set_frequency(sweep_current_hz);
            display_set_value(sweep_display_endpoint);
            return;
        }
    }
    uint32_t span=menu_high_hz-menu_low_hz;
    uint32_t offset=(uint32_t)(((uint64_t)span*elapsed)/t);
    if (sweep_direction_up) sweep_current_hz=menu_low_hz+offset;
    else sweep_current_hz=menu_high_hz-offset;
    if (sweep_current_hz < menu_low_hz) sweep_current_hz=menu_low_hz;
    if (sweep_current_hz > menu_high_hz) sweep_current_hz=menu_high_hz;
    frequency_hz=sweep_current_hz;
    dds_set_frequency(sweep_current_hz);
}

static void battery_process(uint32_t now) {
    if ((int32_t)(now-battery_next_sample_ms) >= 0) battery_take_sample(now);
    if (!battery_initialized) return;
    if (battery_mv <= BATTERY_SHUTDOWN_MV) power_off();

    uint8_t new_mode = (battery_mv <= BATTERY_WARN2_MV) ? 2 : ((battery_mv <= BATTERY_WARN1_MV) ? 1 : 0);
    if (new_mode != warning_period_mode) {
        warning_period_mode=new_mode;
        warning_active=0;
        warning_next_ms=now + ((new_mode==2)?BATTERY_WARN2_PERIOD_MS:BATTERY_WARN1_PERIOD_MS);
    }
    if (new_mode && (int32_t)(now-warning_next_ms)>=0) {
        warning_active=1;
        warning_on_until_ms=now+BATTERY_WARN_ON_MS;
        warning_next_ms=now + ((new_mode==2)?BATTERY_WARN2_PERIOD_MS:BATTERY_WARN1_PERIOD_MS);
    }
    if (warning_active && (int32_t)(now-warning_on_until_ms)>=0) warning_active=0;
}

static void ui_update(uint32_t now) {
    if (warning_active) display_set_leds(0x1Fu);
    else display_set_leds(step_led_mask());

    if (mode==MODE_MENU) {
        if ((uint32_t)(now-menu_last_activity)>=MENU_TIMEOUT_MS) {
            mode=MODE_NORMAL;
            display_set_value(frequency_hz);
        }
    } else if (mode==MODE_SWEEP && sweep_paused) {
        uint32_t phase=(now-pause_blink_start)%(SWEEP_PAUSE_ON_MS+SWEEP_PAUSE_OFF_MS);
        display_set_blank(phase >= SWEEP_PAUSE_ON_MS);
    } else {
        display_set_blank(0);
    }

    if (mode==MODE_NORMAL && now < startup_voltage_until_ms && battery_initialized) {
        display_set_value(battery_mv); /* millivolts, e.g. 7420 */
    } else if (mode==MODE_NORMAL && now >= startup_voltage_until_ms) {
        display_set_value(frequency_hz);
    }
}

int main(void) {
    /* Assert the external power latch immediately. */
    gpio_write(PIN_POWER_HOLD, 1); /* preload output latch before enabling output */
    gpio_output(PIN_POWER_HOLD);
    gpio_input_pullup(PIN_STEP_BUTTON);
    display_init();
    dds_init();
    encoder_init();
    timer_init();
    sei();

    display_set_value(FREQ_DEFAULT_HZ);
    display_set_leds(step_led_mask());
    frequency_hz=FREQ_DEFAULT_HZ;
    dds_set_frequency(frequency_hz);

    for (;;) {
        uint32_t now=millis_now();
        button_poll(now);
        process_encoder(now);
        battery_process(now);
        sweep_update(now);
        ui_update(now);
    }
}
