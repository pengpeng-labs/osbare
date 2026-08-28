#include "osbare/platform.h"

#define IDT_ENTRIES 256u
#define KEY_QUEUE_CAPACITY 64u

typedef struct __attribute__((packed)) IdtGate {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;
    uint8_t attributes;
    uint16_t offset_middle;
    uint32_t offset_high;
    uint32_t reserved;
} IdtGate;

typedef struct __attribute__((packed)) IdtPointer {
    uint16_t limit;
    uint64_t base;
} IdtPointer;

extern void *osbare_exception_stubs[32];
extern void osbare_irq_timer_stub(void);
extern void osbare_irq_keyboard_stub(void);
extern void osbare_isr_default(void);
extern void osbare_idt_load(const IdtPointer *pointer);

static IdtGate idt[IDT_ENTRIES] __attribute__((aligned(16)));
static volatile uint64_t tick_count;
static OsBareKeyEvent key_queue[KEY_QUEUE_CAPACITY];
static volatile uint32_t key_read_index;
static volatile uint32_t key_write_index;
static volatile uint32_t key_count;
static volatile uint64_t key_dropped;
static uint8_t keyboard_extended;

static inline void port_write8(uint16_t port, uint8_t value) {
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t port_read8(uint16_t port) {
    uint8_t value;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static void write_literal(const char *text) {
    int32_t length = 0;
    while (text[length] != 0) {
        ++length;
    }
    osbare_console_write((uint64_t)(uintptr_t)text, length);
}

static void write_u64(uint64_t value) {
    char digits[20];
    int32_t count = 0;
    do {
        digits[count++] = (char)('0' + value % 10u);
        value /= 10u;
    } while (value != 0 && count < (int32_t)sizeof(digits));
    while (count > 0) {
        --count;
        osbare_console_write((uint64_t)(uintptr_t)&digits[count], 1);
    }
}

static void set_gate(uint32_t vector, void *handler) {
    const uint64_t address = (uint64_t)(uintptr_t)handler;
    idt[vector].offset_low = (uint16_t)address;
    idt[vector].selector = 0x08u;
    idt[vector].ist = 0;
    idt[vector].attributes = 0x8Eu;
    idt[vector].offset_middle = (uint16_t)(address >> 16);
    idt[vector].offset_high = (uint32_t)(address >> 32);
    idt[vector].reserved = 0;
}

static void pic_remap(void) {
    port_write8(0x20u, 0x11u);
    port_write8(0xA0u, 0x11u);
    port_write8(0x21u, 0x20u);
    port_write8(0xA1u, 0x28u);
    port_write8(0x21u, 0x04u);
    port_write8(0xA1u, 0x02u);
    port_write8(0x21u, 0x01u);
    port_write8(0xA1u, 0x01u);
    port_write8(0x21u, 0xFCu);
    port_write8(0xA1u, 0xFFu);
}

int32_t osbare_interrupts_init(uint32_t frequency_hz) {
    if (frequency_hz < 19u || frequency_hz > 1000u) {
        return -1;
    }
    for (uint32_t vector = 0; vector < IDT_ENTRIES; ++vector) {
        set_gate(vector, osbare_isr_default);
    }
    for (uint32_t vector = 0; vector < 32u; ++vector) {
        set_gate(vector, osbare_exception_stubs[vector]);
    }
    set_gate(32u, osbare_irq_timer_stub);
    set_gate(33u, osbare_irq_keyboard_stub);
    const IdtPointer pointer = {
        .limit = (uint16_t)(sizeof(idt) - 1u),
        .base = (uint64_t)(uintptr_t)idt,
    };
    osbare_idt_load(&pointer);
    tick_count = 0;
    key_read_index = 0;
    key_write_index = 0;
    key_count = 0;
    key_dropped = 0;
    keyboard_extended = 0;
    pic_remap();
    const uint32_t divisor = 1193182u / frequency_hz;
    port_write8(0x43u, 0x36u);
    port_write8(0x40u, (uint8_t)divisor);
    port_write8(0x40u, (uint8_t)(divisor >> 8));
    return 0;
}

void osbare_interrupt_wait(void) {
    __asm__ volatile("sti; hlt; cli" : : : "memory");
}

uint64_t osbare_clock_ticks(void) {
    return tick_count;
}

int32_t osbare_keyboard_poll(OsBareKeyEvent *event) {
    if (event == 0) {
        return -1;
    }
    if (key_count == 0) {
        return 0;
    }
    *event = key_queue[key_read_index];
    key_read_index = (key_read_index + 1u) % KEY_QUEUE_CAPACITY;
    --key_count;
    return 1;
}

uint64_t osbare_keyboard_dropped(void) {
    return key_dropped;
}

void osbare_timer_irq(void) {
    ++tick_count;
    port_write8(0x20u, 0x20u);
}

void osbare_keyboard_irq(void) {
    const uint8_t raw = port_read8(0x60u);
    if (raw == 0xE0u) {
        keyboard_extended = 1;
        port_write8(0x20u, 0x20u);
        return;
    }
    if (raw == 0xE1u) {
        keyboard_extended = 0;
        port_write8(0x20u, 0x20u);
        return;
    }
    OsBareKeyEvent event = {
        .scan_code = raw & 0x7Fu,
        .pressed = (raw & 0x80u) == 0,
        .extended = keyboard_extended,
        .reserved = 0,
    };
    keyboard_extended = 0;
    if (key_count == KEY_QUEUE_CAPACITY) {
        ++key_dropped;
    } else {
        key_queue[key_write_index] = event;
        key_write_index = (key_write_index + 1u) % KEY_QUEUE_CAPACITY;
        ++key_count;
    }
    port_write8(0x20u, 0x20u);
}

void osbare_trap_dispatch(OsBareTrapFrame *frame, uint64_t cr2) {
    (void)cr2;
    write_literal("OSBARE TRAP vector=");
    write_u64(frame == 0 ? 255u : frame->vector);
    write_literal("\n");
    osbare_halt();
}

void osbare_unexpected_interrupt(void) {
    write_literal("OSBARE UNEXPECTED INTERRUPT\n");
    osbare_halt();
}

