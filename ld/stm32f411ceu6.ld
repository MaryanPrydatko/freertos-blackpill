/*
 * Linker script for the STM32F411CEU6 (Black Pill): tells the linker where flash
 * and RAM are and where each part of the program goes. Sizes and addresses come
 * from the STM32F411xC/E datasheet (memory map). The symbol names (_sidata, _sdata,
 * _edata, _sbss, _ebss, _estack) are the ones ST's startup code expects.
 */

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 512K  /* program, kept without power */
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 128K  /* variables and stacks */
}

ENTRY(Reset_Handler)                    /* first code after reset (startup file) */

_estack     = ORIGIN(RAM) + LENGTH(RAM); /* main's stack starts at the top of RAM, grows down */
_main_stack = 4K;                       /* room kept free for it */

SECTIONS
{
    /* the vector table must be the very first thing in flash: the CPU reads it at reset */
    .isr_vector : { KEEP(*(.isr_vector)) } > FLASH

    /* code and constants stay in flash */
    .text :
    {
        *(.text .text.*)
        *(.rodata .rodata.*)
    } > FLASH

    /* lists of constructors that run before main (global C++ objects) */
    .preinit_array : ALIGN(4)
    {
        __preinit_array_start = .;
        KEEP(*(.preinit_array))
        __preinit_array_end = .;
    } > FLASH
    .init_array : ALIGN(4)
    {
        __init_array_start = .;
        KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*)))
        KEEP(*(.init_array))
        __init_array_end = .;
    } > FLASH

    /* variables with a start value: live in RAM, the start values are stored in flash
       and copied over by the startup code */
    .data : ALIGN(4)
    {
        _sdata = .;
        *(.data .data.*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT> FLASH
    _sidata = LOADADDR(.data);

    /* variables that start at zero (the FreeRTOS heap is one of them): the startup code
       zeroes this range, nothing needs to be stored in flash */
    .bss (NOLOAD) : ALIGN(4)
    {
        _sbss = .;
        *(.bss .bss.*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    /* stop the build if the variables leave no room for main's stack */
    ASSERT(_ebss <= _estack - _main_stack, "RAM is full: no room left for the main stack")
}
