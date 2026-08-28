.macro PUSH_GPRS
    push %rax
    push %rbx
    push %rcx
    push %rdx
    push %rbp
    push %rsi
    push %rdi
    push %r8
    push %r9
    push %r10
    push %r11
    push %r12
    push %r13
    push %r14
    push %r15
.endm

.macro POP_GPRS
    pop %r15
    pop %r14
    pop %r13
    pop %r12
    pop %r11
    pop %r10
    pop %r9
    pop %r8
    pop %rdi
    pop %rsi
    pop %rbp
    pop %rdx
    pop %rcx
    pop %rbx
    pop %rax
.endm

.macro EXCEPTION_NO_ERROR vector
.global osbare_exception_\vector
osbare_exception_\vector:
    pushq $0
    pushq $\vector
    jmp osbare_exception_common
.endm

.macro EXCEPTION_ERROR vector
.global osbare_exception_\vector
osbare_exception_\vector:
    pushq $\vector
    jmp osbare_exception_common
.endm

.macro IRQ_STUB name, handler
.global \name
\name:
    PUSH_GPRS
    mov %rsp, %r12
    and $-16, %rsp
    call \handler
    mov %r12, %rsp
    POP_GPRS
    iretq
.endm

.section .text
.code64
.global entry64
.extern osbare_entry
entry64:
    mov %edi, %r14d
    mov %esi, %r15d

    /* Publish deterministic x86-64 floating-point state to upper layers. */
    mov %cr0, %rax
    and $~0xC, %rax
    or $0x2, %rax
    mov %rax, %cr0
    mov %cr4, %rax
    or $0x600, %rax
    mov %rax, %cr4
    fninit
    ldmxcsr initial_mxcsr(%rip)

    xor %eax, %eax
    mov %ax, %ss
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %fs
    mov %ax, %gs

    lea stack_top(%rip), %rsp
    xor %rbp, %rbp
    cld

    mov %r14, %rdi
    mov %r15, %rsi
    call osbare_entry

1:
    cli
    hlt
    jmp 1b

.global osbare_idt_load
osbare_idt_load:
    lidt (%rdi)
    ret

.global osbare_trigger_invalid_opcode
osbare_trigger_invalid_opcode:
    ud2
    ret

.global osbare_isr_default
osbare_isr_default:
    cli
    call osbare_unexpected_interrupt
1:
    hlt
    jmp 1b

EXCEPTION_NO_ERROR 0
EXCEPTION_NO_ERROR 1
EXCEPTION_NO_ERROR 2
EXCEPTION_NO_ERROR 3
EXCEPTION_NO_ERROR 4
EXCEPTION_NO_ERROR 5
EXCEPTION_NO_ERROR 6
EXCEPTION_NO_ERROR 7
EXCEPTION_ERROR 8
EXCEPTION_NO_ERROR 9
EXCEPTION_ERROR 10
EXCEPTION_ERROR 11
EXCEPTION_ERROR 12
EXCEPTION_ERROR 13
EXCEPTION_ERROR 14
EXCEPTION_NO_ERROR 15
EXCEPTION_NO_ERROR 16
EXCEPTION_ERROR 17
EXCEPTION_NO_ERROR 18
EXCEPTION_NO_ERROR 19
EXCEPTION_NO_ERROR 20
EXCEPTION_ERROR 21
EXCEPTION_NO_ERROR 22
EXCEPTION_NO_ERROR 23
EXCEPTION_NO_ERROR 24
EXCEPTION_NO_ERROR 25
EXCEPTION_NO_ERROR 26
EXCEPTION_NO_ERROR 27
EXCEPTION_NO_ERROR 28
EXCEPTION_ERROR 29
EXCEPTION_ERROR 30
EXCEPTION_NO_ERROR 31

osbare_exception_common:
    PUSH_GPRS
    mov %rsp, %rdi
    mov %cr2, %rsi
    and $-16, %rsp
    call osbare_trap_dispatch
1:
    cli
    hlt
    jmp 1b

IRQ_STUB osbare_irq_timer_stub, osbare_timer_irq
IRQ_STUB osbare_irq_keyboard_stub, osbare_keyboard_irq

.section .rodata
.align 4
initial_mxcsr:
    .long 0x1F80

.align 8
.global osbare_exception_stubs
osbare_exception_stubs:
    .quad osbare_exception_0, osbare_exception_1
    .quad osbare_exception_2, osbare_exception_3
    .quad osbare_exception_4, osbare_exception_5
    .quad osbare_exception_6, osbare_exception_7
    .quad osbare_exception_8, osbare_exception_9
    .quad osbare_exception_10, osbare_exception_11
    .quad osbare_exception_12, osbare_exception_13
    .quad osbare_exception_14, osbare_exception_15
    .quad osbare_exception_16, osbare_exception_17
    .quad osbare_exception_18, osbare_exception_19
    .quad osbare_exception_20, osbare_exception_21
    .quad osbare_exception_22, osbare_exception_23
    .quad osbare_exception_24, osbare_exception_25
    .quad osbare_exception_26, osbare_exception_27
    .quad osbare_exception_28, osbare_exception_29
    .quad osbare_exception_30, osbare_exception_31

.section .bss
.align 16
stack_bottom:
    .skip 16384
stack_top:

.section .note.GNU-stack,"",@progbits
