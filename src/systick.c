#include "board.h"
#include "mcxn236_regs.h"

volatile uint32_t g_milliseconds;

_Static_assert(BOARD_CORE_CLOCK_HZ % 1000U == 0U, "Need an integer 1 ms reload");
_Static_assert(BOARD_CORE_CLOCK_HZ / 1000U <= 0x1000000U, "SysTick is 24 bits");

void systick_init(void)
{
    SYSTICK_CTRL = 0U;
    SYSTICK_LOAD = (BOARD_CORE_CLOCK_HZ / 1000U) - 1U;
    SYSTICK_VAL = 0U;
    SCB_SHPR3 = (SCB_SHPR3 & UINT32_C(0x00FFFFFF)) | UINT32_C(0x80000000);
    SYSTICK_CTRL = SYSTICK_CPU_CLOCK | SYSTICK_TICKINT | SYSTICK_ENABLE;
}

void SysTick_Handler(void)
{
    ++g_milliseconds;
}

void delay_ms(uint32_t milliseconds)
{
    const uint32_t start = g_milliseconds;
    /* Unsigned subtraction tolerates tick wraparound. Call from thread mode
     * with interrupts enabled; the caller requests delays below 2^31 ms. */
    while ((uint32_t)(g_milliseconds - start) < milliseconds) {
        cpu_wait_for_interrupt();
    }
}
