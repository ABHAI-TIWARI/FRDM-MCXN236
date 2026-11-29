#include "board.h"
#include "mcxn236_regs.h"

void led_init(void)
{
    const uint32_t clocks = SYSCON_PORT4_MASK | SYSCON_GPIO4_MASK;
    SYSCON_AHBCLKCTRLSET0 = clocks;
    (void)SYSCON_AHBCLKCTRL0;
    /* Release reset; do not pulse reset on the entire port. */
    SYSCON_PRESETCTRLCLR0 = clocks;
    cpu_sync();

    /* Preload HIGH (off) before enabling outputs to prevent a startup flash. */
    GPIO4_PDDR &= ~LED_ALL;
    GPIO4_PSOR = LED_ALL;
    PORT4_PCR(LED_RED_PIN) = PORT_PCR_GPIO | PORT_PCR_IBE;
    PORT4_PCR(LED_GREEN_PIN) = PORT_PCR_GPIO | PORT_PCR_IBE;
    PORT4_PCR(LED_BLUE_PIN) = PORT_PCR_GPIO | PORT_PCR_IBE;
    GPIO4_PDDR |= LED_ALL;
}

void led_write(uint32_t on_mask)
{
    on_mask &= LED_ALL;
    /* D13 is active low. Atomic set/clear registers preserve other GPIO pins. */
    GPIO4_PSOR = LED_ALL & ~on_mask;
    GPIO4_PCOR = on_mask;
}
