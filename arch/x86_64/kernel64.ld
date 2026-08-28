ENTRY(entry64)

PHDRS {
    text PT_LOAD FLAGS(5);
    rodata PT_LOAD FLAGS(4);
    data PT_LOAD FLAGS(6);
}

SECTIONS {
    . = 0x200000;
    __kernel_start = .;

    .text : {
        *(.text*)
    } :text

    . = ALIGN(0x1000);
    .rodata : {
        *(.rodata*)
        *(.eh_frame*)
    } :rodata

    . = ALIGN(0x1000);
    .data : {
        *(.data*)
    } :data

    .bss (NOLOAD) : {
        *(.bss*)
        *(COMMON)
    } :data

    __kernel_end = ALIGN(0x1000);
}

