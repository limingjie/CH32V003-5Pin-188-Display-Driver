/*
 * Mokxi-only simulator firmware for the 2.5-digit, 5-pin Charlieplexed
 * display. Unlike counter188_systick.c, it polls the display phases
 * because Mokxi's CH32V003 model has no PFIC interrupt controller.
 * counter188_systick.c is the real firmware; its SysTick ISR refreshes
 * the display and leaves main() free for sensor collection.
 */

#include "display188_driver.h"
#include "button.h"

int main(void)
{
    SystemInit();
    Delay_Ms(100);
    display188_init();

    button_init();

    uint16_t counter           = 0;
    int8_t   direction         = 1;
    uint8_t  count_hex         = 0;
    uint8_t  phase_count       = 0;
    uint16_t frame_accumulator = 0;
    uint8_t  test_active       = 0;
    uint8_t  test_index        = 0;
    uint16_t test_elapsed      = 0;
    uint32_t scan_period       = Ticks_from_Ms(1);
    uint32_t next_scan         = SysTick->CNT;
    display188_show(counter, count_hex);

    while (1)
    {
        display188_scan_phase();
        next_scan += scan_period;
        while ((int32_t)(SysTick->CNT - next_scan) < 0)
        {
        }

        enum button_event event = button_update();
        if (!test_active && event == BUTTON_EVENT_SINGLE)
        {
            counter188_reverse(&direction);
        }
        else if (!test_active && event == BUTTON_EVENT_DOUBLE)
        {
            count_hex   = !count_hex;
            counter     = 0;
            direction   = 1;
            active_icon = ICON_K1;
            display188_show(counter, count_hex);
        }
        else if (event == BUTTON_EVENT_LONG)
        {
            test_active            = !test_active;
            display188_test_active = test_active;
            test_index             = 0;
            test_elapsed           = 0;
            phase_count            = 0;
            frame_accumulator      = 0;
            if (test_active)
            {
                display188_show_test_segment(test_index);
            }
            else
            {
                display188_show(counter, count_hex);
            }
        }

        if (test_active)
        {
            if (++test_elapsed >= 500)
            {
                test_elapsed = 0;
                if (++test_index == DISPLAY_SEGMENT_COUNT)
                {
                    test_index = 0;
                }
                display188_show_test_segment(test_index);
            }
            continue;
        }

        if (++phase_count == DISPLAY_PIN_COUNT)
        {
            phase_count = 0;

            frame_accumulator += DISPLAY_STEP_HZ * DISPLAY_PIN_COUNT;
            if (frame_accumulator >= DISPLAY_SCAN_HZ)
            {
                frame_accumulator -= DISPLAY_SCAN_HZ;
                counter188_step(&counter, &direction, count_hex);
                display188_show(counter, count_hex);
            }
        }
    }
}
