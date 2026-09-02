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

    /*
     * The ELF64 kernel is embedded as a flat binary in the outer Multiboot
     * image. A trailing loadable byte makes objcopy materialize the NOLOAD
     * BSS address range, so boot modules are placed after runtime memory.
     */
    . = ALIGN(0x1000);
    .image_end : {
        BYTE(0)
    } :data

    __kernel_end = .;
}
