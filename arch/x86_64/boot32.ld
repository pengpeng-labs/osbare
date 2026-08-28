ENTRY(_start)

PHDRS {
    boot_text PT_LOAD FLAGS(5);
    boot_data PT_LOAD FLAGS(6);
    kernel PT_LOAD FLAGS(5);
}

SECTIONS {
    . = 0x100000;

    .multiboot : {
        *(.multiboot)
    } :boot_text

    .text : {
        *(.text*)
    } :boot_text

    .rodata : {
        *(.rodata*)
    } :boot_text

    .data : {
        *(.data*)
    } :boot_data

    .bss : {
        *(.bss*)
        *(COMMON)
    } :boot_data

    . = 0x200000;
    .kernel : {
        *(.kernel)
    } :kernel
}

