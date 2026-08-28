#ifndef OSBARE_PLATFORM_H
#define OSBARE_PLATFORM_H

#include <stdint.h>

#define OSBARE_ABI_VERSION 1u
#define OSBARE_ARCH_X86_64 1u
#define OSBARE_BOOT_MULTIBOOT1 1u
#define OSBARE_MULTIBOOT1_MAGIC 0x2BADB002u
#define OSBARE_MAX_MEMORY_REGIONS 64u
#define OSBARE_MAX_BOOT_MODULES 8u

enum {
    OSBARE_BOOT_VALID = 1u << 0,
    OSBARE_BOOT_TRUNCATED_REGIONS = 1u << 1,
    OSBARE_BOOT_TRUNCATED_MODULES = 1u << 2,
};

typedef struct OsBareMemoryRegion {
    uint64_t base;
    uint64_t length;
    uint64_t kind;
    uint64_t reserved;
} OsBareMemoryRegion;

typedef struct OsBareBootModule {
    uint64_t start;
    uint64_t end;
    uint64_t name;
    uint64_t name_length;
} OsBareBootModule;

typedef struct OsBareBootInfo {
    uint64_t abi_version;
    uint64_t architecture;
    uint64_t boot_protocol;
    uint64_t flags;
    uint64_t raw_boot_info;
    uint64_t memory_regions;
    uint64_t memory_region_count;
    uint64_t boot_modules;
    uint64_t boot_module_count;
    uint64_t command_line;
    uint64_t command_line_length;
} OsBareBootInfo;

typedef struct OsBareKeyEvent {
    uint64_t scan_code;
    uint64_t pressed;
    uint64_t extended;
    uint64_t reserved;
} OsBareKeyEvent;

typedef struct OsBareDateTime {
    uint64_t year;
    uint64_t month;
    uint64_t day;
    uint64_t hour;
    uint64_t minute;
    uint64_t second;
} OsBareDateTime;

typedef struct OsBareTrapFrame {
    uint64_t r15;
    uint64_t r14;
    uint64_t r13;
    uint64_t r12;
    uint64_t r11;
    uint64_t r10;
    uint64_t r9;
    uint64_t r8;
    uint64_t rdi;
    uint64_t rsi;
    uint64_t rbp;
    uint64_t rdx;
    uint64_t rcx;
    uint64_t rbx;
    uint64_t rax;
    uint64_t vector;
    uint64_t error;
    uint64_t rip;
    uint64_t cs;
    uint64_t rflags;
} OsBareTrapFrame;

typedef struct OsBarePacketRequirements {
    uint64_t arena_size;
    uint64_t arena_alignment;
    uint64_t maximum_frame_size;
    uint64_t reserved;
} OsBarePacketRequirements;

_Static_assert(sizeof(OsBareMemoryRegion) == 32, "OsBareMemoryRegion ABI");
_Static_assert(sizeof(OsBareBootModule) == 32, "OsBareBootModule ABI");
_Static_assert(sizeof(OsBareBootInfo) == 88, "OsBareBootInfo ABI");
_Static_assert(sizeof(OsBareKeyEvent) == 32, "OsBareKeyEvent ABI");
_Static_assert(sizeof(OsBareDateTime) == 48, "OsBareDateTime ABI");
_Static_assert(sizeof(OsBareTrapFrame) == 160, "OsBareTrapFrame ABI");
_Static_assert(sizeof(OsBarePacketRequirements) == 32,
    "OsBarePacketRequirements ABI");

void osbare_console_clear(void);
void osbare_console_write(uint64_t data, int32_t length);
void osbare_halt(void) __attribute__((noreturn));
void osbare_reboot(void) __attribute__((noreturn));

int32_t osbare_interrupts_init(uint32_t frequency_hz);
void osbare_interrupt_wait(void);
uint64_t osbare_clock_ticks(void);
int32_t osbare_keyboard_poll(OsBareKeyEvent *event);
uint64_t osbare_keyboard_dropped(void);
void osbare_trigger_invalid_opcode(void);

int32_t osbare_entropy_fill(uint64_t destination, int32_t length);
int32_t osbare_rtc_read(OsBareDateTime *result);

int32_t osbare_block_probe(void);
int32_t osbare_block_read(uint64_t sector, uint64_t destination, int32_t capacity);
int32_t osbare_block_write(uint64_t sector, uint64_t source, int32_t length);
int32_t osbare_block_flush(void);

OsBarePacketRequirements osbare_packet_requirements(void);
int32_t osbare_packet_init(uint64_t arena, uint64_t arena_size);
int32_t osbare_packet_mac(uint64_t destination, int32_t capacity);
int32_t osbare_packet_send(uint64_t source, int32_t length);
int32_t osbare_packet_receive(uint64_t destination, int32_t capacity);

/* Supplied by the linked upper layer. */
void osbare_main(const OsBareBootInfo *boot_info);

#endif
