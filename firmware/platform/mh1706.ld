ENTRY(Reset_Handler)

/* Application region from the thesis Keil build. The first 512 flash
 * bytes are reserved for the boot image header. */
MEMORY
{
    FLASH (rx)  : ORIGIN = 0x00800200, LENGTH = 128K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 32K
}

__stack_top = ORIGIN(RAM) + LENGTH(RAM);
__stack_limit = __stack_top - 16K;

PHDRS
{
    flash PT_LOAD FLAGS(5);
    ram PT_LOAD FLAGS(6);
}

SECTIONS
{
    .isr_vector : {
        KEEP(*(.isr_vector))
    } > FLASH :flash

    .text : {
        *(.text .text.*)
        *(.rodata .rodata.*)
    } > FLASH :flash

    .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) } > FLASH :flash
    .ARM.exidx : {
        __exidx_start = .;
        *(.ARM.exidx* .gnu.linkonce.armexidx.*)
        __exidx_end = .;
    } > FLASH :flash

    .data : ALIGN(4) {
        __data_start = .;
        *(.data .data.*)
        . = ALIGN(4);
        __data_end = .;
    } > RAM AT > FLASH :ram
    __data_load = LOADADDR(.data);

    .bss (NOLOAD) : ALIGN(4) {
        __bss_start = .;
        *(.bss .bss.*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > RAM :ram
}

ASSERT(SIZEOF(.isr_vector) == 42 * 4, "MH1706 must have 42 vector entries")
ASSERT(ADDR(.isr_vector) == ORIGIN(FLASH), "The vector table must start at the application address")
ASSERT(__bss_end <= __stack_limit, "Static data overlaps the reserved stack")
