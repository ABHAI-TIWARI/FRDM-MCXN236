/* Our own Cortex-M33 startup. IRQ order follows NXP; see THIRD_PARTY_NOTICES.md. */
.syntax unified
.cpu cortex-m33
.thumb

.section .isr_vector, "a", %progbits
.balign 1024
.global __Vectors
.type __Vectors, %object
__Vectors:
    .word __StackTop
    .word Reset_Handler
    .word NMI_Handler
    .word HardFault_Handler
    .word MemManage_Handler
    .word BusFault_Handler
    .word UsageFault_Handler
    .word SecureFault_Handler
    .word __image_size       /* 0x20: NXP ROM image length, including .data LMA. */
    .word 0                  /* 0x24: plain development image, no CRC. */
    .word 0                  /* 0x28: CRC / extended header, unused for type 0. */
    .word SVC_Handler
    .word DebugMon_Handler
    .word 0                  /* 0x34: load address 0, execute from internal flash. */
    .word PendSV_Handler
    .word SysTick_Handler
#define IRQ_ENTRY(handler) .word handler
#include "irq_handlers.def"
#undef IRQ_ENTRY
.size __Vectors, . - __Vectors

.section .text.Reset_Handler, "ax", %progbits
.balign 4
.global Reset_Handler
.type Reset_Handler, %function
.thumb_func
Reset_Handler:
    cpsid i
    /* NXP's normal startup disables SRAM ECC to expose the full RAM size.
     * Do this before any C prologue uses a stack at the top of that RAM. */
    ldr r0, =0x40000E44
    movs r1, #0
    str r1, [r0]
    dsb

    ldr r0, =__StackTop
    msr msp, r0
    ldr r0, =__StackLimit
    msr msplim, r0
    ldr r0, =0xE000ED08     /* SCB VTOR */
    ldr r1, =__Vectors
    str r1, [r0]
    dsb
    isb

    /* Copy initialized objects from their flash load address into SRAM. */
    ldr r0, =__data_load
    ldr r1, =__data_start
    ldr r2, =__data_end
1:
    cmp r1, r2
    bhs 2f
    ldr r3, [r0], #4
    str r3, [r1], #4
    b 1b
2:
    /* C requires static storage without an initializer to start at zero. */
    ldr r1, =__bss_start
    ldr r2, =__bss_end
    movs r3, #0
3:
    cmp r1, r2
    bhs 4f
    str r3, [r1], #4
    b 3b
4:
    bl system_init
    bl main
    /* Returning from main is an error in this firmware. */
    b Default_Handler
.size Reset_Handler, . - Reset_Handler
.ltorg

.section .text.Default_Handler, "ax", %progbits
.balign 4
.global Default_Handler
.type Default_Handler, %function
.thumb_func
Default_Handler:
    cpsid i
    mrs r0, ipsr
    ldr r1, =g_fault_exception
    str r0, [r1]
5:
    b 5b                   /* No BKPT: safe to stop here without a debugger. */
.size Default_Handler, . - Default_Handler
.ltorg

.macro WEAK_DEFAULT name
    .weak \name
    .thumb_set \name, Default_Handler
.endm
WEAK_DEFAULT NMI_Handler
WEAK_DEFAULT HardFault_Handler
WEAK_DEFAULT MemManage_Handler
WEAK_DEFAULT BusFault_Handler
WEAK_DEFAULT UsageFault_Handler
WEAK_DEFAULT SecureFault_Handler
WEAK_DEFAULT SVC_Handler
WEAK_DEFAULT DebugMon_Handler
WEAK_DEFAULT PendSV_Handler
WEAK_DEFAULT SysTick_Handler
#define IRQ_ENTRY(handler) WEAK_DEFAULT handler
#include "irq_handlers.def"
#undef IRQ_ENTRY

.section .note.GNU-stack, "", %progbits
