OUTPUT_FORMAT("elf32-tradlittlemips")
ENTRY(_start)

MEMORY {
    ram (rwx) : ORIGIN = 0x80010000, LENGTH = 2M - 0x10000
}

SECTIONS {
    . = 0x80010000;

    .text : {
        *(.text.entry)
        *(.text*)
        *(.rodata*)
        *(.rdata*)
    } > ram

    .data : {
        *(.data*)
        *(.sdata*)
    } > ram

    . = ALIGN(4);
    _bss_start = .;
    .bss : {
        *(.sbss*)
        *(.bss*)
        *(COMMON)
    } > ram
    . = ALIGN(4);
    _bss_end = .;
}
