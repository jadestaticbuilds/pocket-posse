MEMORY {
    rom   (rx)  : ORIGIN = 0x08000000, LENGTH = 32M
    iwram (rwx) : ORIGIN = 0x03000000, LENGTH = 32K
}
SECTIONS {
    .crt0 0x08000000 : { *(.crt0) } > rom
    .text : { *(.text*) } > rom
    .rodata : { *(.rodata*) } > rom
    . = ALIGN(4);
    __data_lma = .;
    .data : AT(__data_lma) {
        __data_start = .;
        *(.data*)
        . = ALIGN(4);
        __data_end = .;
    } > iwram
    .bss : {
        __bss_start = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > iwram
}
