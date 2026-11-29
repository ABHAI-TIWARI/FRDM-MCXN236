/* Glitch-detector initialization adapted from NXP system_MCXN236.c.
 * Copyright 2016 Freescale Semiconductor, Inc.
 * Copyright 2016-2024 NXP
 * SPDX-License-Identifier: BSD-3-Clause
 * See THIRD_PARTY_NOTICES.md. This is development-board initialization.
 */
#include "board.h"
#include "mcxn236_regs.h"

volatile uint32_t g_startup_status;
volatile uint32_t g_fault_exception;

static void wait_for_bits(volatile uint32_t *reg, uint32_t mask,
                          uint32_t expected, uint32_t error_code)
{
    for (uint32_t attempt = 0U; attempt < UINT32_C(1000000); ++attempt) {
        if ((*reg & mask) == expected) {
            return;
        }
    }
    g_startup_status = error_code;
    for (;;) {
        __asm volatile ("nop");
    }
}

static void development_glitch_detector_init(void)
{
    /* Match NXP's development startup before changing clocks.
     * These are volatile registers, not CMPA/CFPA provisioning writes. */
    SYSCON_AHBCLKCTRLSET2 = SYSCON_GDET_MASK;
    (void)SYSCON_AHBCLKCTRL2;
    for (uint32_t index = 0U; index < 2U; ++index) {
        ITRC_RESET_SEL(index) =
            (ITRC_RESET_SEL(index) & ~ITRC_IN9_MASK) | ITRC_IN9_DISABLED;
    }
    SPC_ACTIVE_CFG |= SPC_GLITCH_DISABLE;
    SPC_GLITCH_DETECT_SC &= ~SPC_GLITCH_LOCK;
    SPC_GLITCH_DETECT_SC = UINT32_C(0x3C);
    SPC_GLITCH_DETECT_SC |= SPC_GLITCH_LOCK;
    for (uint32_t index = 0U; index < 2U; ++index) {
        ITRC_RESET_SEL(index) =
            (ITRC_RESET_SEL(index) & ~ITRC_IN0_MASK) | ITRC_IN0_DISABLED;
    }
    GDET0_ENABLE = 0U;
    GDET1_ENABLE = 0U;
}

void system_init(void)
{
    /* Remove interrupt state inherited from a bootloader/debug session. */
    SYSTICK_CTRL = 0U;
    SCB_ICSR = BIT(25) | BIT(27); /* Clear pending SysTick and PendSV. */
    for (uint32_t index = 0U; index < 5U; ++index) {
        NVIC_ICER(index) = UINT32_MAX;
        NVIC_ICPR(index) = UINT32_MAX;
    }

    development_glitch_detector_init();

    /* SIRC / FRO12M is already available following normal ROM boot.
     * Explicitly select it so timing does not depend on the prior core clock. */
    SYSCON_AHBCLKCTRLSET2 = SYSCON_SCG_MASK;
    (void)SYSCON_AHBCLKCTRL2;
    wait_for_bits(&SCG_SIRCCSR, SCG_SIRC_VALID, SCG_SIRC_VALID, 0xE001U);
    SCG_RCCR = (SCG_RCCR & ~SCG_SCS_MASK) | SCG_SCS_SIRC;
    wait_for_bits(&SCG_CSR, SCG_SCS_MASK, SCG_SCS_SIRC, 0xE002U);
    /* Divide by one (encoded as zero). Preserve safe ROM voltage/wait states. */
    SYSCON_AHBCLKDIV = 0U;
    wait_for_bits(&SYSCON_AHBCLKDIV, BIT(31), 0U, 0xE003U);
    cpu_sync();
    g_startup_status = UINT32_C(0x600D0001);
}
