.section .multiboot, "a"
.align 4
.long 0x1BADB002
.long 0x00000003
.long -(0x1BADB002 + 0x00000003)

.section .text
.code32
.global _start
_start:
    mov %eax, multiboot_magic32
    mov %ebx, multiboot_info32

    /* PML4, PDPT and four page directories at 0x1000..0x6fff. */
    xor %eax, %eax
    mov $0x1000, %edi
    mov $0x6000, %ecx
    rep stosb

    movl $(0x2000 | 3), 0x1000
    movl $(0x3000 | 3), 0x2000
    movl $(0x4000 | 3), 0x2008
    movl $(0x5000 | 3), 0x2010
    movl $(0x6000 | 3), 0x2018

    /* Identity-map the first 4 GiB, including PCI MMIO, with 2 MiB pages. */
    mov $0x83, %eax
    mov $0x3000, %edi
    mov $2048, %ecx
1:
    mov %eax, (%edi)
    add $0x200000, %eax
    add $8, %edi
    loop 1b

    mov $0x1000, %eax
    mov %eax, %cr3

    lgdt gdtr64

    mov %cr4, %eax
    bts $5, %eax
    mov %eax, %cr4

    mov $0xC0000080, %ecx
    rdmsr
    bts $8, %eax
    wrmsr

    mov %cr0, %eax
    bts $31, %eax
    mov %eax, %cr0

    mov multiboot_magic32, %edi
    mov multiboot_info32, %esi
    ljmp $0x08, $0x200000

.align 16
gdtr64:
    .word gdt64_end - gdt64_begin - 1
    .long gdt64_begin
    .long 0

.align 16
gdt64_begin:
    .long 0x00000000, 0x00000000
    .long 0x00000000, 0x00209800
    .long 0x00000000, 0x00009000
gdt64_end:

.section .data
.align 4
multiboot_magic32:
    .long 0
multiboot_info32:
    .long 0
