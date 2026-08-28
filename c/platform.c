#include "osbare/platform.h"

#define COM1 0x3F8u
#define VGA_WIDTH 80u
#define VGA_HEIGHT 25u
#define VGA_MEMORY ((volatile uint16_t *)(uintptr_t)0xB8000u)

static OsBareMemoryRegion memory_regions[OSBARE_MAX_MEMORY_REGIONS];
static OsBareBootModule boot_modules[OSBARE_MAX_BOOT_MODULES];
static OsBareBootInfo boot_info;
static uint32_t vga_row;
static uint32_t vga_column;

static inline void port_write8(uint16_t port, uint8_t value) {
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t port_read8(uint16_t port) {
    uint8_t value;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static uint32_t bounded_string_length(uint32_t address, uint32_t maximum) {
    const uint8_t *text = (const uint8_t *)(uintptr_t)address;
    if (address == 0) {
        return 0;
    }
    for (uint32_t length = 0; length < maximum; ++length) {
        if (text[length] == 0) {
            return length;
        }
    }
    return 0;
}

static void uart_init(void) {
    port_write8(COM1 + 1, 0x00);
    port_write8(COM1 + 3, 0x80);
    port_write8(COM1 + 0, 0x03);
    port_write8(COM1 + 1, 0x00);
    port_write8(COM1 + 3, 0x03);
    port_write8(COM1 + 2, 0xC7);
    port_write8(COM1 + 4, 0x0B);
}

static void uart_write8(uint8_t value) {
    while ((port_read8(COM1 + 5) & 0x20u) == 0) {
    }
    port_write8(COM1, value);
}

static void vga_clear_row(uint32_t row) {
    for (uint32_t column = 0; column < VGA_WIDTH; ++column) {
        VGA_MEMORY[row * VGA_WIDTH + column] = 0x0720u;
    }
}

void osbare_console_clear(void) {
    for (uint32_t row = 0; row < VGA_HEIGHT; ++row) {
        vga_clear_row(row);
    }
    vga_row = 0;
    vga_column = 0;
}

static void vga_write8(uint8_t value) {
    if (value == '\r') {
        vga_column = 0;
        return;
    }
    if (value == '\n') {
        vga_column = 0;
        ++vga_row;
    } else if (value >= 0x20u && value <= 0x7Eu) {
        VGA_MEMORY[vga_row * VGA_WIDTH + vga_column] = (uint16_t)(0x0700u | value);
        ++vga_column;
        if (vga_column == VGA_WIDTH) {
            vga_column = 0;
            ++vga_row;
        }
    }
    if (vga_row == VGA_HEIGHT) {
        osbare_console_clear();
    }
}

void osbare_console_write(uint64_t data, int32_t length) {
    const uint8_t *bytes = (const uint8_t *)(uintptr_t)data;
    if (bytes == 0 || length <= 0) {
        return;
    }
    for (int32_t index = 0; index < length; ++index) {
        if (bytes[index] == '\n') {
            uart_write8('\r');
        }
        uart_write8(bytes[index]);
        vga_write8(bytes[index]);
    }
}

static void write_literal(const char *text) {
    int32_t length = 0;
    while (text[length] != 0) {
        ++length;
    }
    osbare_console_write((uint64_t)(uintptr_t)text, length);
}

static int boot_snapshot(uint64_t magic, uint64_t raw_info) {
    const uint8_t *raw = (const uint8_t *)(uintptr_t)raw_info;
    if (magic != OSBARE_MULTIBOOT1_MAGIC || raw_info == 0) {
        return -1;
    }

    const uint32_t flags = *(const uint32_t *)(const void *)(raw + 0);
    boot_info.abi_version = OSBARE_ABI_VERSION;
    boot_info.architecture = OSBARE_ARCH_X86_64;
    boot_info.boot_protocol = OSBARE_BOOT_MULTIBOOT1;
    boot_info.flags = OSBARE_BOOT_VALID;
    boot_info.raw_boot_info = raw_info;
    boot_info.memory_regions = (uint64_t)(uintptr_t)memory_regions;
    boot_info.boot_modules = (uint64_t)(uintptr_t)boot_modules;

    if ((flags & (1u << 6)) == 0) {
        return -2;
    }
    const uint32_t mmap_length = *(const uint32_t *)(const void *)(raw + 44);
    const uint32_t mmap_address = *(const uint32_t *)(const void *)(raw + 48);
    uint64_t cursor = mmap_address;
    const uint64_t end = cursor + mmap_length;
    if (end < cursor || end > 0x100000000ull) {
        return -3;
    }
    while (cursor < end) {
        if (cursor + 24u > end) {
            return -4;
        }
        const uint8_t *entry = (const uint8_t *)(uintptr_t)cursor;
        const uint32_t size = *(const uint32_t *)(const void *)entry;
        const uint64_t next = cursor + (uint64_t)size + 4u;
        if (size < 20u || next <= cursor || next > end) {
            return -5;
        }
        const uint64_t base = *(const uint64_t *)(const void *)(entry + 4);
        const uint64_t length = *(const uint64_t *)(const void *)(entry + 12);
        const uint32_t kind = *(const uint32_t *)(const void *)(entry + 20);
        if (base + length < base) {
            return -6;
        }
        if (boot_info.memory_region_count < OSBARE_MAX_MEMORY_REGIONS) {
            OsBareMemoryRegion *region =
                &memory_regions[boot_info.memory_region_count++];
            region->base = base;
            region->length = length;
            region->kind = kind;
            region->reserved = 0;
        } else {
            boot_info.flags |= OSBARE_BOOT_TRUNCATED_REGIONS;
        }
        cursor = next;
    }

    if ((flags & (1u << 3)) != 0) {
        const uint32_t count = *(const uint32_t *)(const void *)(raw + 20);
        const uint32_t address = *(const uint32_t *)(const void *)(raw + 24);
        if (count > 0 && (address == 0 || address > 0xFFFFFF7Fu)) {
            return -7;
        }
        const uint32_t admitted = count < OSBARE_MAX_BOOT_MODULES
            ? count : OSBARE_MAX_BOOT_MODULES;
        if (count > admitted) {
            boot_info.flags |= OSBARE_BOOT_TRUNCATED_MODULES;
        }
        for (uint32_t index = 0; index < admitted; ++index) {
            const uint8_t *module =
                (const uint8_t *)(uintptr_t)(address + index * 16u);
            OsBareBootModule *snapshot = &boot_modules[boot_info.boot_module_count++];
            snapshot->start = *(const uint32_t *)(const void *)(module + 0);
            snapshot->end = *(const uint32_t *)(const void *)(module + 4);
            snapshot->name = *(const uint32_t *)(const void *)(module + 8);
            snapshot->name_length = bounded_string_length((uint32_t)snapshot->name, 4096);
            if (snapshot->end <= snapshot->start) {
                return -8;
            }
        }
    }

    if ((flags & (1u << 2)) != 0) {
        const uint32_t address = *(const uint32_t *)(const void *)(raw + 16);
        boot_info.command_line = address;
        boot_info.command_line_length = bounded_string_length(address, 4096);
    }
    return boot_info.memory_region_count == 0 ? -9 : 0;
}

void osbare_halt(void) {
    for (;;) {
        __asm__ volatile("cli; hlt");
    }
}

void osbare_reboot(void) {
    for (uint32_t attempt = 0; attempt < 1000000u; ++attempt) {
        if ((port_read8(0x64u) & 0x02u) == 0) {
            port_write8(0x64u, 0xFEu);
        }
    }
    osbare_halt();
}

static uint8_t cmos_read(uint8_t reg) {
    port_write8(0x70u, (uint8_t)(reg | 0x80u));
    return port_read8(0x71u);
}

static uint8_t from_bcd(uint8_t value) {
    return (uint8_t)((value & 0x0Fu) + ((value >> 4) * 10u));
}

int32_t osbare_rtc_read(OsBareDateTime *result) {
    if (result == 0) {
        return -1;
    }
    uint32_t guard = 100000u;
    while ((cmos_read(0x0Au) & 0x80u) != 0 && --guard != 0) {
    }
    if (guard == 0) {
        return -2;
    }
    uint8_t second = cmos_read(0x00u);
    uint8_t minute = cmos_read(0x02u);
    uint8_t hour = cmos_read(0x04u);
    uint8_t day = cmos_read(0x07u);
    uint8_t month = cmos_read(0x08u);
    uint8_t year = cmos_read(0x09u);
    uint8_t century = cmos_read(0x32u);
    const uint8_t status_b = cmos_read(0x0Bu);
    const uint8_t afternoon = hour & 0x80u;
    hour &= 0x7Fu;
    if ((status_b & 0x04u) == 0) {
        second = from_bcd(second);
        minute = from_bcd(minute);
        hour = from_bcd(hour);
        day = from_bcd(day);
        month = from_bcd(month);
        year = from_bcd(year);
        century = from_bcd(century);
    }
    if ((status_b & 0x02u) == 0) {
        if (afternoon != 0 && hour < 12u) {
            hour = (uint8_t)(hour + 12u);
        } else if (afternoon == 0 && hour == 12u) {
            hour = 0;
        }
    }
    if (century == 0) {
        century = 20;
    }
    result->year = (uint64_t)century * 100u + year;
    result->month = month;
    result->day = day;
    result->hour = hour;
    result->minute = minute;
    result->second = second;
    if (result->year < 2000u || result->month < 1u || result->month > 12u
        || result->day < 1u || result->day > 31u || result->hour > 23u
        || result->minute > 59u || result->second > 60u) {
        return -3;
    }
    return 0;
}

static int rdrand_supported(void) {
    uint32_t eax = 1;
    uint32_t ebx;
    uint32_t ecx;
    uint32_t edx;
    __asm__ volatile("cpuid"
                     : "+a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx));
    (void)ebx;
    (void)edx;
    return (ecx & (1u << 30)) != 0;
}

int32_t osbare_entropy_fill(uint64_t destination, int32_t length) {
    uint8_t *output = (uint8_t *)(uintptr_t)destination;
    if (output == 0 || length <= 0 || length > 4096 || !rdrand_supported()) {
        return -1;
    }
    int32_t written = 0;
    while (written < length) {
        uint64_t sample = 0;
        uint8_t success = 0;
        for (uint32_t retry = 0; retry < 16u && success == 0; ++retry) {
            __asm__ volatile("rdrand %0; setc %1" : "=r"(sample), "=qm"(success));
        }
        if (success == 0) {
            for (int32_t index = 0; index < written; ++index) {
                output[index] = 0;
            }
            return -2;
        }
        for (uint32_t byte = 0; byte < 8u && written < length; ++byte) {
            output[written++] = (uint8_t)(sample >> (byte * 8u));
        }
    }
    return written;
}

void osbare_entry(uint64_t multiboot_magic, uint64_t multiboot_info) {
    uart_init();
    osbare_console_clear();
    if (boot_snapshot(multiboot_magic, multiboot_info) != 0) {
        write_literal("OSBARE BOOT SNAPSHOT FAIL\n");
        osbare_halt();
    }
    osbare_main(&boot_info);
    write_literal("OSBARE RETURNED\n");
    osbare_halt();
}
