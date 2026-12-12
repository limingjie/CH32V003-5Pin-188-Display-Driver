#ifndef BUTTON_H
#define BUTTON_H

#include "ch32v003fun.h"
#include "ch32v003_GPIO_branchless.h"

#define BUTTON_GPIO_PIN        GPIOv_from_PORT_PIN(GPIO_port_D, 5)
#define BUTTON_DEBOUNCE_MS     20
#define BUTTON_DOUBLE_CLICK_MS 300
#define BUTTON_LONG_PRESS_MS   1000

enum button_event
{
    BUTTON_EVENT_NONE,
    BUTTON_EVENT_SINGLE,
    BUTTON_EVENT_DOUBLE,
    BUTTON_EVENT_LONG,
};

static void button_init(void)
{
    GPIO_port_enable(GPIO_port_D);
    GPIO_pinMode(BUTTON_GPIO_PIN, GPIO_pinMode_I_pullUp, GPIO_Speed_10MHz);
}

// Call once per millisecond so the gesture timers use millisecond units.
static enum button_event button_update(void)
{
    static uint8_t    previous_raw      = 1;
    static uint8_t    stable_raw        = 1;
    static uint8_t    debounce_samples  = 0;
    static uint8_t    button_is_pressed = 0;
    static uint8_t    second_press      = 0;
    static uint8_t    long_press_sent   = 0;
    static uint8_t    pending_single    = 0;
    static uint16_t   press_ms          = 0;
    static uint16_t   double_click_ms   = 0;
    enum button_event event             = BUTTON_EVENT_NONE;
    uint8_t           raw               = GPIO_digitalRead(BUTTON_GPIO_PIN);

    if (raw != previous_raw)
    {
        previous_raw     = raw;
        debounce_samples = 0;
    }
    else if (debounce_samples < BUTTON_DEBOUNCE_MS)
    {
        debounce_samples++;
    }

    if (pending_single && !button_is_pressed && raw)
    {
        if (++double_click_ms >= BUTTON_DOUBLE_CLICK_MS)
        {
            pending_single = 0;
            event          = BUTTON_EVENT_SINGLE;
        }
    }

    if (debounce_samples >= BUTTON_DEBOUNCE_MS && raw != stable_raw)
    {
        stable_raw = raw;

        if (!stable_raw)
        {
            button_is_pressed = 1;
            press_ms          = 0;
            long_press_sent   = 0;
            second_press      = pending_single && double_click_ms < BUTTON_DOUBLE_CLICK_MS;
        }
        else
        {
            button_is_pressed = 0;

            if (long_press_sent)
            {
                long_press_sent = 0;
                second_press    = 0;
            }
            else if (second_press)
            {
                pending_single = 0;
                second_press   = 0;
                event          = BUTTON_EVENT_DOUBLE;
            }
            else
            {
                pending_single  = 1;
                double_click_ms = 0;
            }
        }
    }

    if (button_is_pressed && !raw && !long_press_sent && ++press_ms >= BUTTON_LONG_PRESS_MS)
    {
        pending_single  = 0;
        second_press    = 0;
        long_press_sent = 1;
        event           = BUTTON_EVENT_LONG;
    }

    return event;
}

#endif
