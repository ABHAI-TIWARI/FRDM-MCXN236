#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>

#define BOARD_CORE_CLOCK_HZ UINT32_C(12000000)
#define LED_RED_PIN   18U
#define LED_GREEN_PIN 19U
#define LED_BLUE_PIN  17U
#define LED_RED   (UINT32_C(1) << LED_RED_PIN)
#define LED_GREEN (UINT32_C(1) << LED_GREEN_PIN)
#define LED_BLUE  (UINT32_C(1) << LED_BLUE_PIN)
#define LED_ALL   (LED_RED | LED_GREEN | LED_BLUE)

void system_init(void);
void led_init(void);
/* A set bit in on_mask means that LED should be visibly ON. */
void led_write(uint32_t on_mask);
void systick_init(void);
void delay_ms(uint32_t milliseconds);
void SysTick_Handler(void);
int main(void);

extern volatile uint32_t g_startup_status;
extern volatile uint32_t g_fault_exception;
extern volatile uint32_t g_milliseconds;
extern volatile uint32_t g_blink_period_ms;
extern volatile uint32_t g_completed_cycles;

#endif
