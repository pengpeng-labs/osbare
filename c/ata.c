#include "osbare/platform.h"

enum {
    ATA_DATA = 0x1F0,
    ATA_SECTOR_COUNT = 0x1F2,
    ATA_LBA_LOW = 0x1F3,
    ATA_LBA_MID = 0x1F4,
    ATA_LBA_HIGH = 0x1F5,
    ATA_DRIVE = 0x1F6,
    ATA_STATUS = 0x1F7,
    ATA_COMMAND = 0x1F7,
    ATA_ALT_STATUS = 0x3F6,
};

static int32_t sector_count;

static inline uint8_t port_read8(uint16_t port) {
    uint8_t value;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline uint16_t port_read16(uint16_t port) {
    uint16_t value;
    __asm__ volatile("inw %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline void port_write8(uint16_t port, uint8_t value) {
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline void port_write16(uint16_t port, uint16_t value) {
    __asm__ volatile("outw %0, %1" : : "a"(value), "Nd"(port));
}

static void ata_delay(void) {
    (void)port_read8(ATA_ALT_STATUS);
    (void)port_read8(ATA_ALT_STATUS);
    (void)port_read8(ATA_ALT_STATUS);
    (void)port_read8(ATA_ALT_STATUS);
}

static int wait_ready(int require_data) {
    for (uint32_t attempt = 0; attempt < 1000000u; ++attempt) {
        const uint8_t status = port_read8(ATA_STATUS);
        if (status == 0 || status == 0xFFu) {
            return -1;
        }
        if ((status & 0x80u) == 0) {
            if ((status & 0x21u) != 0) {
                return -2;
            }
            if (!require_data || (status & 0x08u) != 0) {
                return 0;
            }
        }
    }
    return -3;
}

static int select_sector(uint64_t sector) {
    if (sector > 0x0FFFFFFFu || sector >= (uint64_t)sector_count) {
        return -1;
    }
    const uint32_t lba = (uint32_t)sector;
    port_write8(ATA_DRIVE, (uint8_t)(0xE0u | ((lba >> 24) & 0x0Fu)));
    ata_delay();
    port_write8(ATA_SECTOR_COUNT, 1);
    port_write8(ATA_LBA_LOW, (uint8_t)lba);
    port_write8(ATA_LBA_MID, (uint8_t)(lba >> 8));
    port_write8(ATA_LBA_HIGH, (uint8_t)(lba >> 16));
    return 0;
}

int32_t osbare_block_probe(void) {
    port_write8(ATA_DRIVE, 0xA0u);
    ata_delay();
    port_write8(ATA_SECTOR_COUNT, 0);
    port_write8(ATA_LBA_LOW, 0);
    port_write8(ATA_LBA_MID, 0);
    port_write8(ATA_LBA_HIGH, 0);
    port_write8(ATA_COMMAND, 0xECu);
    if (wait_ready(1) != 0) {
        sector_count = 0;
        return -1;
    }
    uint32_t sectors = 0;
    for (uint32_t index = 0; index < 256u; ++index) {
        const uint16_t word = port_read16(ATA_DATA);
        if (index == 60u) {
            sectors = word;
        } else if (index == 61u) {
            sectors |= (uint32_t)word << 16;
        }
    }
    if (sectors == 0 || sectors > 0x0FFFFFFFu || sectors > 0x7FFFFFFFu) {
        sector_count = 0;
        return -2;
    }
    sector_count = (int32_t)sectors;
    return sector_count;
}

int32_t osbare_block_read(uint64_t sector, uint64_t destination, int32_t capacity) {
    uint8_t *output = (uint8_t *)(uintptr_t)destination;
    if (sector_count <= 0 || output == 0 || capacity < 512 || select_sector(sector) != 0) {
        return -1;
    }
    port_write8(ATA_COMMAND, 0x20u);
    if (wait_ready(1) != 0) {
        return -2;
    }
    for (uint32_t index = 0; index < 256u; ++index) {
        const uint16_t word = port_read16(ATA_DATA);
        output[index * 2u] = (uint8_t)word;
        output[index * 2u + 1u] = (uint8_t)(word >> 8);
    }
    return 512;
}

int32_t osbare_block_write(uint64_t sector, uint64_t source, int32_t length) {
    const uint8_t *input = (const uint8_t *)(uintptr_t)source;
    if (sector_count <= 0 || input == 0 || length != 512 || select_sector(sector) != 0) {
        return -1;
    }
    port_write8(ATA_COMMAND, 0x30u);
    if (wait_ready(1) != 0) {
        return -2;
    }
    for (uint32_t index = 0; index < 256u; ++index) {
        const uint16_t word = (uint16_t)input[index * 2u]
            | (uint16_t)((uint16_t)input[index * 2u + 1u] << 8);
        port_write16(ATA_DATA, word);
    }
    return wait_ready(0) == 0 ? 512 : -3;
}

int32_t osbare_block_flush(void) {
    if (sector_count <= 0) {
        return -1;
    }
    port_write8(ATA_DRIVE, 0xE0u);
    port_write8(ATA_COMMAND, 0xE7u);
    return wait_ready(0);
}

