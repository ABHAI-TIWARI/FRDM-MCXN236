#include "board.h"
#include "mcxn236_regs.h"

/* These deliberately exercise both .data copy and .bss zero initialization.
 * The period can be changed from GDB while the firmware is running/stopped. */
volatile uint32_t g_blink_period_ms = 100U;
volatile uint32_t g_completed_cycles;

int main(void)
{
    led_init();
    systick_init();
    cpu_enable_interrupts();

    for (;;) {
        led_write(LED_RED);
        delay_ms(g_blink_period_ms);
        led_write(LED_GREEN);
        delay_ms(g_blink_period_ms);
        led_write(LED_BLUE);
        delay_ms(g_blink_period_ms);
        led_write(0U);
        delay_ms(g_blink_period_ms);
        ++g_completed_cycles;
    }
}
