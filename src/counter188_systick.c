/*
 * Real CH32V003J4M6 firmware for the 2.5-digit, 5-pin Charlieplexed
 * display. Unlike counter188_mokxi_polling.c, SysTick refreshes the
 * display in an ISR so the main loop remains free for sensor collection.
 */

#include "display188_driver.h"
#include "button.h"

#define SYSTICK_CTLR_STE   (1 << 0)
#define SYSTICK_CTLR_STIE  (1 << 1)
#define SYSTICK_CTLR_STCLK (1 << 2)

static void systick_init(void)
{
    SysTick->CTLR = 0;
    NVIC_EnableIRQ(SysTicK_IRQn);
    SysTick->CMP  = (FUNCONF_SYSTEM_CORE_CLOCK / DISPLAY_SCAN_HZ) - 1;
    SysTick->CNT  = 0;
    SysTick->CTLR = SYSTICK_CTLR_STE | SYSTICK_CTLR_STIE | SYSTICK_CTLR_STCLK;
}

__attribute__((interrupt)) void SysTick_Handler(void)
{
    SysTick->CMP += FUNCONF_SYSTEM_CORE_CLOCK / DISPLAY_SCAN_HZ;
    SysTick->SR = 0;
    display188_scan_phase();
}

int main(void)
{
    SystemInit();
    Delay_Ms(100);
    display188_init();
    button_init();
    systick_init();

    uint16_t counter          = 0;
    int8_t   direction        = 1;
    uint8_t  count_hex        = 0;
    uint8_t  test_active      = 0;
    uint8_t  test_index       = 0;
    uint16_t test_elapsed     = 0;
    uint16_t step_accumulator = 0;
    display188_show(counter, count_hex);

    while (1)
    {
        Delay_Ms(1);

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
            step_accumulator       = 0;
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

        step_accumulator += DISPLAY_STEP_HZ;
        if (step_accumulator >= DISPLAY_SCAN_HZ)
        {
            step_accumulator -= DISPLAY_SCAN_HZ;
            counter188_step(&counter, &direction, count_hex);
            display188_show(counter, count_hex);
        }
    }
}
