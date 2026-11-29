/* Internal flash and contiguous data SRAM, following NXP's MCXN236_flash.ld.
 * SRAMX at 0x04000000 is intentionally unused by this first exercise. */
ENTRY(Reset_Handler)

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x00000000, LENGTH = 1M
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 224K
}

__StackTop = ORIGIN(RAM) + LENGTH(RAM);
__StackLimit = __StackTop - 4K;

SECTIONS
{
    .isr_vector ORIGIN(FLASH) :
    {
        KEEP(*(.isr_vector))
    } > FLASH

    /* Keep the same 1 KiB vector reservation as NXP's SDK linker script. */
    .text ORIGIN(FLASH) + 0x400 :
    {
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    .ARM.extab : { *(.ARM.extab*) } > FLASH
    .ARM.exidx : { *(.ARM.exidx*) } > FLASH

    .data :
    {
        . = ALIGN(4);
        __data_start = .;
        *(.data*)
        . = ALIGN(4);
        __data_end = .;
    } > RAM AT> FLASH
    __data_load = LOADADDR(.data);
    __image_size = LOADADDR(.data) + SIZEOF(.data) - ORIGIN(FLASH);

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        __bss_start = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > RAM

    /DISCARD/ : { *(.comment) *(.note*) }

    ASSERT(SIZEOF(.isr_vector) == 172 * 4, "MCXN236 needs 172 vector entries")
    ASSERT(SIZEOF(.isr_vector) <= 0x400, "Vector reservation overflow")
    ASSERT((__StackTop & 7) == 0, "Stack must be 8-byte aligned")
    ASSERT(__bss_end <= __StackLimit, "RAM objects overlap the reserved stack")
    ASSERT(__image_size <= LENGTH(FLASH), "Flash image is too large")
}
