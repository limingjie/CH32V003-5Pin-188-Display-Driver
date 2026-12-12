#ifndef DISPLAY188_DRIVER_H
#define DISPLAY188_DRIVER_H

#include "ch32v003fun.h"
#include "ch32v003_GPIO_branchless.h"

#define DISPLAY_PIN_COUNT     5
#define DISPLAY_SEGMENT_COUNT 18
#define DISPLAY_SCAN_HZ       1000UL
#ifndef DISPLAY_STEP_HZ
    #define DISPLAY_STEP_HZ 5UL
#endif

#if DISPLAY_STEP_HZ < 1 || DISPLAY_STEP_HZ > DISPLAY_SCAN_HZ
    #error "DISPLAY_STEP_HZ must be between 1 and DISPLAY_SCAN_HZ"
#endif

static const uint8_t display188_pins[DISPLAY_PIN_COUNT] = {
    GPIOv_from_PORT_PIN(GPIO_port_C, 4),  // Display PIN1
    GPIOv_from_PORT_PIN(GPIO_port_C, 2),  // Display PIN2
    GPIOv_from_PORT_PIN(GPIO_port_C, 1),  // Display PIN3
    GPIOv_from_PORT_PIN(GPIO_port_A, 1),  // Display PIN4
    GPIOv_from_PORT_PIN(GPIO_port_A, 2),  // Display PIN5
};

enum display_icon
{
    ICON_OFF,
    ICON_K1,
    ICON_K2,
};

enum digit_segment
{
    DIGIT_A = 1 << 0,
    DIGIT_B = 1 << 1,
    DIGIT_C = 1 << 2,
    DIGIT_D = 1 << 3,
    DIGIT_E = 1 << 4,
    DIGIT_F = 1 << 5,
    DIGIT_G = 1 << 6,
};

#define DISPLAY_K1_INDEX                     16
#define DISPLAY_K2_INDEX                     17
#define DISPLAY_SEGMENT_PAIR(anode, cathode) (((anode) << 3) | (cathode))
#define DISPLAY_SEGMENT_ANODE(pair)          ((pair) >> 3)
#define DISPLAY_SEGMENT_CATHODE(pair)        ((pair) & 0x07)

/*
 * Editable segment map: each byte packs {anode pin index, cathode pin index}.
 * Pin indices follow display188_pins[] order. Rows are sorted by physical
 * display layout: hundreds, tens, ones (each A-G), then icons. This is also
 * the segment-test order.
 *
 * Physical layout, left to right:
 *
 *                 --A2--        --A3--
 *        B1      F2    B2      F3    B3      K1
 *                 --G2--        --G3--
 *        C1      E2    C2      E3    C3      K2
 *                 --D2--        --D3--
 *
 * The hundreds position only has B1/C1; K1/K2 are separate icon segments.
 */
static const uint8_t segment_map[DISPLAY_SEGMENT_COUNT] = {
    DISPLAY_SEGMENT_PAIR(2, 3),  // B1: PIN3 -> PIN4
    DISPLAY_SEGMENT_PAIR(1, 3),  // C1: PIN2 -> PIN4
    DISPLAY_SEGMENT_PAIR(1, 2),  // A2: PIN2 -> PIN3
    DISPLAY_SEGMENT_PAIR(2, 1),  // B2: PIN3 -> PIN2
    DISPLAY_SEGMENT_PAIR(3, 2),  // C2: PIN4 -> PIN3
    DISPLAY_SEGMENT_PAIR(3, 1),  // D2: PIN4 -> PIN2
    DISPLAY_SEGMENT_PAIR(4, 1),  // E2: PIN5 -> PIN2
    DISPLAY_SEGMENT_PAIR(4, 2),  // F2: PIN5 -> PIN3
    DISPLAY_SEGMENT_PAIR(4, 3),  // G2: PIN5 -> PIN4
    DISPLAY_SEGMENT_PAIR(0, 1),  // A3: PIN1 -> PIN2
    DISPLAY_SEGMENT_PAIR(1, 0),  // B3: PIN2 -> PIN1
    DISPLAY_SEGMENT_PAIR(0, 2),  // C3: PIN1 -> PIN3
    DISPLAY_SEGMENT_PAIR(2, 0),  // D3: PIN3 -> PIN1
    DISPLAY_SEGMENT_PAIR(0, 3),  // E3: PIN1 -> PIN4
    DISPLAY_SEGMENT_PAIR(3, 0),  // F3: PIN4 -> PIN1
    DISPLAY_SEGMENT_PAIR(4, 0),  // G3: PIN5 -> PIN1
    DISPLAY_SEGMENT_PAIR(2, 4),  // K1: PIN3 -> PIN5
    DISPLAY_SEGMENT_PAIR(1, 4),  // K2: PIN2 -> PIN5
};

static const uint8_t digit_patterns[16] = {
    DIGIT_A | DIGIT_B | DIGIT_C | DIGIT_D | DIGIT_E | DIGIT_F,            // 0
    DIGIT_B | DIGIT_C,                                                    // 1
    DIGIT_A | DIGIT_B | DIGIT_D | DIGIT_E | DIGIT_G,                      // 2
    DIGIT_A | DIGIT_B | DIGIT_C | DIGIT_D | DIGIT_G,                      // 3
    DIGIT_B | DIGIT_C | DIGIT_F | DIGIT_G,                                // 4
    DIGIT_A | DIGIT_C | DIGIT_D | DIGIT_F | DIGIT_G,                      // 5
    DIGIT_A | DIGIT_C | DIGIT_D | DIGIT_E | DIGIT_F | DIGIT_G,            // 6
    DIGIT_A | DIGIT_B | DIGIT_C,                                          // 7
    DIGIT_A | DIGIT_B | DIGIT_C | DIGIT_D | DIGIT_E | DIGIT_F | DIGIT_G,  // 8
    DIGIT_A | DIGIT_B | DIGIT_C | DIGIT_D | DIGIT_F | DIGIT_G,            // 9
    DIGIT_A | DIGIT_B | DIGIT_C | DIGIT_E | DIGIT_F | DIGIT_G,            // A
    DIGIT_C | DIGIT_D | DIGIT_E | DIGIT_F | DIGIT_G,                      // b
    DIGIT_A | DIGIT_D | DIGIT_E | DIGIT_F,                                // C
    DIGIT_B | DIGIT_C | DIGIT_D | DIGIT_E | DIGIT_G,                      // d
    DIGIT_A | DIGIT_D | DIGIT_E | DIGIT_F | DIGIT_G,                      // E
    DIGIT_A | DIGIT_E | DIGIT_F | DIGIT_G,                                // F
};

static volatile uint32_t display188_lit_segments;

// K1 blinks while counting up; K2 blinks while counting down.
static volatile uint8_t active_icon            = ICON_K1;
static volatile uint8_t display188_test_active = 0;

static void display188_show(uint16_t value, uint8_t count_hex)
{
    uint8_t ones;
    uint8_t tens;
    uint8_t hundreds;

    if (count_hex)
    {
        ones     = value & 0xF;
        tens     = (value >> 4) & 0xF;
        hundreds = value >> 8;
    }
    else
    {
        uint16_t remaining = value;
        hundreds           = 0;
        tens               = 0;

        while (remaining >= 100)
        {
            remaining -= 100;
            hundreds++;
        }

        while (remaining >= 10)
        {
            remaining -= 10;
            tens++;
        }

        ones = remaining;
    }

    // Segment-map indices: hundreds 0-1, tens 2-8, and ones 9-15.
    uint32_t active = (uint32_t)digit_patterns[ones] << 9;

    if (tens != 0 || hundreds != 0)
    {
        active |= (uint32_t)digit_patterns[tens] << 2;
    }

    if (hundreds != 0)
    {
        active |= 0x03;
    }

    display188_lit_segments = active;
}

static void counter188_step(uint16_t* counter, int8_t* direction, uint8_t count_hex)
{
    uint16_t counter_max = count_hex ? 0x1FF : 199;

    if (*direction > 0)
    {
        if (*counter == counter_max)
        {
            *direction = -1;
            (*counter)--;
        }
        else
        {
            (*counter)++;
        }
    }
    else if (*counter == 0)
    {
        *direction = 1;
        (*counter)++;
    }
    else
    {
        (*counter)--;
    }

    active_icon = active_icon == ICON_OFF ? (*direction > 0 ? ICON_K1 : ICON_K2) : ICON_OFF;
}

static void counter188_reverse(int8_t* direction)
{
    *direction  = -*direction;
    active_icon = *direction > 0 ? ICON_K1 : ICON_K2;
}

static void display188_show_test_segment(uint8_t index)
{
    display188_lit_segments = 1UL << index;
}

static inline void display188_scan_phase(void)
{
    static uint8_t phase    = 0;
    uint8_t        cathodes = 0;
    uint32_t       active   = display188_lit_segments;

    for (uint8_t i = 0; i < DISPLAY_PIN_COUNT; i++)
    {
        GPIO_pinMode(display188_pins[i], GPIO_pinMode_I_floating, GPIO_Speed_10MHz);
    }

    for (uint8_t i = 0; i < DISPLAY_SEGMENT_COUNT; i++)
    {
        uint8_t segment_is_active = (active & (1UL << i)) != 0;

        if (!display188_test_active && i == DISPLAY_K1_INDEX)
        {
            segment_is_active = active_icon == ICON_K1;
        }
        else if (!display188_test_active && i == DISPLAY_K2_INDEX)
        {
            segment_is_active = active_icon == ICON_K2;
        }

        if (DISPLAY_SEGMENT_ANODE(segment_map[i]) == phase && segment_is_active)
        {
            cathodes |= 1 << DISPLAY_SEGMENT_CATHODE(segment_map[i]);
        }
    }

    if (cathodes != 0)
    {
        // Set output latches while floating, then enable only this phase's pins.
        GPIO_digitalWrite(display188_pins[phase], high);
        GPIO_pinMode(display188_pins[phase], GPIO_pinMode_O_pushPull, GPIO_Speed_10MHz);

        for (uint8_t i = 0; i < DISPLAY_PIN_COUNT; i++)
        {
            if (cathodes & (1 << i))
            {
                GPIO_digitalWrite(display188_pins[i], low);
                GPIO_pinMode(display188_pins[i], GPIO_pinMode_O_pushPull, GPIO_Speed_10MHz);
            }
        }
    }

    if (++phase == DISPLAY_PIN_COUNT)
    {
        phase = 0;
    }
}

static void display188_init(void)
{
    GPIO_port_enable(GPIO_port_A);
    GPIO_port_enable(GPIO_port_C);

    for (uint8_t i = 0; i < DISPLAY_PIN_COUNT; i++)
    {
        GPIO_pinMode(display188_pins[i], GPIO_pinMode_I_floating, GPIO_Speed_10MHz);
    }
}

#endif
