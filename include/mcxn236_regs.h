/* Minimal MCXN236 register definitions. No SDK or CMSIS include dependency.
 * Reference: NXP MCXN236.h, revision recorded in docs/SOURCES.md.
 */
#ifndef MCXN236_REGS_H
#define MCXN236_REGS_H

#include <stdint.h>

#define REG32(address) (*(volatile uint32_t *)(uintptr_t)(address))
#define BIT(number) (UINT32_C(1) << (number))

/* Default (0x400...) peripheral aliases used by NXP's non-TrustZone example. */
#define SYSCON_BASE UINT32_C(0x40000000)
#define SYSCON_PRESETCTRLCLR0 REG32(SYSCON_BASE + 0x140U)
#define SYSCON_AHBCLKCTRL0    REG32(SYSCON_BASE + 0x200U)
#define SYSCON_AHBCLKCTRL2    REG32(SYSCON_BASE + 0x208U)
#define SYSCON_AHBCLKCTRLSET0 REG32(SYSCON_BASE + 0x220U)
#define SYSCON_AHBCLKCTRLSET2 REG32(SYSCON_BASE + 0x228U)
#define SYSCON_AHBCLKDIV      REG32(SYSCON_BASE + 0x380U)
#define SYSCON_PORT4_MASK BIT(17)
#define SYSCON_GPIO4_MASK BIT(23)
#define SYSCON_SCG_MASK   BIT(26)
#define SYSCON_GDET_MASK  BIT(29)

#define GPIO4_BASE UINT32_C(0x4009E000)
#define GPIO4_PDOR REG32(GPIO4_BASE + 0x40U)
#define GPIO4_PSOR REG32(GPIO4_BASE + 0x44U)
#define GPIO4_PCOR REG32(GPIO4_BASE + 0x48U)
#define GPIO4_PTOR REG32(GPIO4_BASE + 0x4CU)
#define GPIO4_PDDR REG32(GPIO4_BASE + 0x54U)

#define PORT4_BASE UINT32_C(0x4011A000)
#define PORT4_PCR(pin) REG32(PORT4_BASE + 0x80U + (4U * (pin)))
#define PORT_PCR_GPIO UINT32_C(0) /* MCXN236 GPIO is ALT0. */
#define PORT_PCR_IBE BIT(12)

#define SCG_BASE UINT32_C(0x40044000)
#define SCG_CSR     REG32(SCG_BASE + 0x10U)
#define SCG_RCCR    REG32(SCG_BASE + 0x14U)
#define SCG_SIRCCSR REG32(SCG_BASE + 0x200U)
#define SCG_SCS_MASK (UINT32_C(0xF) << 24)
#define SCG_SCS_SIRC (UINT32_C(2) << 24)
#define SCG_SIRC_VALID BIT(24)

#define ITRC_BASE UINT32_C(0x40026000)
#define ITRC_RESET_SEL(index) REG32(ITRC_BASE + 0x28U + (4U * (index)))
#define ITRC_IN9_MASK (UINT32_C(3) << 18)
#define ITRC_IN9_DISABLED (UINT32_C(2) << 18)
#define ITRC_IN0_MASK UINT32_C(3)
#define ITRC_IN0_DISABLED UINT32_C(2)
#define SPC_ACTIVE_CFG REG32(UINT32_C(0x40045100))
#define SPC_GLITCH_DETECT_SC REG32(UINT32_C(0x40045144))
#define SPC_GLITCH_DISABLE BIT(12)
#define SPC_GLITCH_LOCK BIT(16)
#define GDET0_ENABLE REG32(UINT32_C(0x40024008))
#define GDET1_ENABLE REG32(UINT32_C(0x40025008))

#define SYSTICK_CTRL  REG32(UINT32_C(0xE000E010))
#define SYSTICK_LOAD  REG32(UINT32_C(0xE000E014))
#define SYSTICK_VAL   REG32(UINT32_C(0xE000E018))
#define SYSTICK_ENABLE BIT(0)
#define SYSTICK_TICKINT BIT(1)
#define SYSTICK_CPU_CLOCK BIT(2)
#define SCB_ICSR  REG32(UINT32_C(0xE000ED04))
#define SCB_SHPR3 REG32(UINT32_C(0xE000ED20))
#define NVIC_ICER(index) REG32(UINT32_C(0xE000E180) + (4U * (index)))
#define NVIC_ICPR(index) REG32(UINT32_C(0xE000E280) + (4U * (index)))

static inline void cpu_sync(void)
{
    __asm volatile ("dsb\nisb" ::: "memory");
}

static inline void cpu_enable_interrupts(void)
{
    __asm volatile ("cpsie i" ::: "memory");
}

static inline void cpu_wait_for_interrupt(void)
{
    __asm volatile ("wfi" ::: "memory");
}

#endif
