#include "osbare/platform.h"

#define E1000_VENDOR 0x8086u
#define E1000_DEVICE 0x100Eu
#define DESCRIPTOR_COUNT 8u
#define FRAME_SIZE 2048u
#define REQUIRED_ARENA_SIZE 34816u
#define REQUIRED_ARENA_ALIGNMENT 128u

typedef struct __attribute__((packed)) TxDescriptor {
    uint64_t address;
    uint16_t length;
    uint8_t checksum_offset;
    uint8_t command;
    uint8_t status;
    uint8_t checksum_start;
    uint16_t special;
} TxDescriptor;

typedef struct __attribute__((packed)) RxDescriptor {
    uint64_t address;
    uint16_t length;
    uint16_t checksum;
    uint8_t status;
    uint8_t errors;
    uint16_t special;
} RxDescriptor;

static volatile uint32_t *registers;
static volatile TxDescriptor *tx_ring;
static volatile RxDescriptor *rx_ring;
static uint8_t *tx_buffers;
static uint8_t *rx_buffers;
static uint32_t tx_tail;
static uint32_t rx_tail;
static uint8_t mac_address[6];
static uint8_t tx_submitted[DESCRIPTOR_COUNT];
static int32_t ready;

static inline void port_write32(uint16_t port, uint32_t value) {
    __asm__ volatile("outl %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint32_t port_read32(uint16_t port) {
    uint32_t value;
    __asm__ volatile("inl %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static uint32_t pci_address(uint32_t device, uint32_t reg) {
    return 0x80000000u | (device << 11) | (reg & 0xFCu);
}

static uint32_t pci_read(uint32_t device, uint32_t reg) {
    port_write32(0xCF8u, pci_address(device, reg));
    return port_read32(0xCFCu);
}

static void pci_write(uint32_t device, uint32_t reg, uint32_t value) {
    port_write32(0xCF8u, pci_address(device, reg));
    port_write32(0xCFCu, value);
}

static uint32_t mmio_read(uint32_t offset) {
    return registers[offset / 4u];
}

static void mmio_write(uint32_t offset, uint32_t value) {
    registers[offset / 4u] = value;
}

static int32_t find_device(void) {
    for (uint32_t device = 0; device < 32u; ++device) {
        const uint32_t id = pci_read(device, 0);
        if ((id & 0xFFFFu) == E1000_VENDOR && (id >> 16) == E1000_DEVICE) {
            return (int32_t)device;
        }
    }
    return -1;
}

static int32_t eeprom_read(uint32_t address, uint16_t *result) {
    mmio_write(0x14u, (address << 8) | 1u);
    for (uint32_t attempt = 0; attempt < 1000000u; ++attempt) {
        const uint32_t value = mmio_read(0x14u);
        if ((value & 0x10u) != 0) {
            *result = (uint16_t)(value >> 16);
            return 0;
        }
    }
    return -1;
}

static uintptr_t align_up(uintptr_t value, uintptr_t alignment) {
    return (value + alignment - 1u) & ~(alignment - 1u);
}

OsBarePacketRequirements osbare_packet_requirements(void) {
    const OsBarePacketRequirements requirements = {
        .arena_size = REQUIRED_ARENA_SIZE,
        .arena_alignment = REQUIRED_ARENA_ALIGNMENT,
        .maximum_frame_size = FRAME_SIZE,
        .reserved = 0,
    };
    return requirements;
}

int32_t osbare_packet_init(uint64_t arena, uint64_t arena_size) {
    ready = 0;
    if (arena == 0 || arena_size < REQUIRED_ARENA_SIZE) {
        return -1;
    }
    const int32_t device = find_device();
    if (device < 0) {
        return -2;
    }
    const uint32_t bar0 = pci_read((uint32_t)device, 0x10u);
    if ((bar0 & 1u) != 0) {
        return -3;
    }
    uint64_t mmio = bar0 & 0xFFFFFFF0u;
    if ((bar0 & 0x6u) == 0x4u) {
        mmio |= (uint64_t)pci_read((uint32_t)device, 0x14u) << 32;
    }
    if (mmio == 0 || mmio >= 0x100000000ull) {
        return -4;
    }
    registers = (volatile uint32_t *)(uintptr_t)mmio;
    pci_write((uint32_t)device, 0x04u, pci_read((uint32_t)device, 0x04u) | 0x06u);
    mmio_write(0xD8u, 0xFFFFFFFFu);
    mmio_write(0x00u, mmio_read(0x00u) | 0x04000000u);
    uint32_t attempt = 0;
    while ((mmio_read(0x00u) & 0x04000000u) != 0 && ++attempt < 1000000u) {
    }
    if (attempt == 1000000u) {
        return -5;
    }
    mmio_write(0xD8u, 0xFFFFFFFFu);
    mmio_write(0x00u, mmio_read(0x00u) | 0x60u);

    for (uint32_t word = 0; word < 3u; ++word) {
        uint16_t value;
        if (eeprom_read(word, &value) != 0) {
            return -6;
        }
        mac_address[word * 2u] = (uint8_t)value;
        mac_address[word * 2u + 1u] = (uint8_t)(value >> 8);
    }
    mmio_write(0x5400u, (uint32_t)mac_address[0]
        | (uint32_t)mac_address[1] << 8 | (uint32_t)mac_address[2] << 16
        | (uint32_t)mac_address[3] << 24);
    mmio_write(0x5404u,
        (uint32_t)mac_address[4] | (uint32_t)mac_address[5] << 8 | 0x80000000u);

    uintptr_t cursor = align_up((uintptr_t)arena, REQUIRED_ARENA_ALIGNMENT);
    const uintptr_t arena_end = (uintptr_t)arena + arena_size;
    tx_ring = (volatile TxDescriptor *)cursor;
    cursor += sizeof(TxDescriptor) * DESCRIPTOR_COUNT;
    rx_ring = (volatile RxDescriptor *)cursor;
    cursor += sizeof(RxDescriptor) * DESCRIPTOR_COUNT;
    tx_buffers = (uint8_t *)cursor;
    cursor += FRAME_SIZE * DESCRIPTOR_COUNT;
    rx_buffers = (uint8_t *)cursor;
    cursor += FRAME_SIZE * DESCRIPTOR_COUNT;
    if (cursor > arena_end) {
        return -7;
    }

    for (uint32_t index = 0; index < DESCRIPTOR_COUNT; ++index) {
        tx_ring[index].address = (uint64_t)(uintptr_t)(tx_buffers + index * FRAME_SIZE);
        tx_ring[index].length = 0;
        tx_ring[index].command = 0;
        tx_ring[index].status = 1;
        tx_ring[index].checksum_start = 0;
        tx_ring[index].special = 0;
        tx_submitted[index] = 0;
        rx_ring[index].address = (uint64_t)(uintptr_t)(rx_buffers + index * FRAME_SIZE);
        rx_ring[index].length = 0;
        rx_ring[index].checksum = 0;
        rx_ring[index].status = 0;
        rx_ring[index].errors = 0;
        rx_ring[index].special = 0;
    }
    tx_tail = 0;
    rx_tail = DESCRIPTOR_COUNT - 1u;

    const uint64_t tx_address = (uint64_t)(uintptr_t)tx_ring;
    const uint64_t rx_address = (uint64_t)(uintptr_t)rx_ring;
    mmio_write(0x3800u, (uint32_t)tx_address);
    mmio_write(0x3804u, (uint32_t)(tx_address >> 32));
    mmio_write(0x3808u, sizeof(TxDescriptor) * DESCRIPTOR_COUNT);
    mmio_write(0x3810u, 0);
    mmio_write(0x3818u, 0);
    mmio_write(0x2800u, (uint32_t)rx_address);
    mmio_write(0x2804u, (uint32_t)(rx_address >> 32));
    mmio_write(0x2808u, sizeof(RxDescriptor) * DESCRIPTOR_COUNT);
    mmio_write(0x2810u, 0);
    mmio_write(0x2818u, rx_tail);
    mmio_write(0x0400u, 0x0000000Au);
    mmio_write(0x0410u, 0x0060200Au);
    mmio_write(0x0100u, 0x04008002u);
    ready = 1;
    return 0;
}

int32_t osbare_packet_mac(uint64_t destination, int32_t capacity) {
    uint8_t *output = (uint8_t *)(uintptr_t)destination;
    if (!ready || output == 0 || capacity < 6) {
        return -1;
    }
    for (uint32_t index = 0; index < 6u; ++index) {
        output[index] = mac_address[index];
    }
    return 6;
}

int32_t osbare_packet_send(uint64_t source, int32_t length) {
    const uint8_t *input = (const uint8_t *)(uintptr_t)source;
    if (!ready || input == 0 || length < 14 || length > (int32_t)FRAME_SIZE) {
        return -1;
    }
    const uint32_t index = tx_tail;
    if (tx_submitted[index] != 0 && (tx_ring[index].status & 1u) == 0) {
        return -2;
    }
    for (int32_t byte = 0; byte < length; ++byte) {
        tx_buffers[index * FRAME_SIZE + (uint32_t)byte] = input[byte];
    }
    tx_ring[index].length = (uint16_t)length;
    tx_ring[index].command = 0x0Bu;
    tx_ring[index].status = 0;
    tx_submitted[index] = 1;
    __asm__ volatile("" : : : "memory");
    tx_tail = (index + 1u) % DESCRIPTOR_COUNT;
    mmio_write(0x3818u, tx_tail);
    for (uint32_t attempt = 0; attempt < 1000000u; ++attempt) {
        if ((tx_ring[index].status & 1u) != 0) {
            return length;
        }
    }
    return -3;
}

int32_t osbare_packet_receive(uint64_t destination, int32_t capacity) {
    uint8_t *output = (uint8_t *)(uintptr_t)destination;
    if (!ready || output == 0 || capacity < 0) {
        return -1;
    }
    const uint32_t index = (rx_tail + 1u) % DESCRIPTOR_COUNT;
    if ((rx_ring[index].status & 1u) == 0) {
        return 0;
    }
    __asm__ volatile("" : : : "memory");
    const uint16_t length = rx_ring[index].length;
    if (length > (uint16_t)capacity) {
        rx_ring[index].status = 0;
        rx_tail = index;
        mmio_write(0x2818u, rx_tail);
        return -2;
    }
    for (uint32_t byte = 0; byte < length; ++byte) {
        output[byte] = rx_buffers[index * FRAME_SIZE + byte];
    }
    rx_ring[index].status = 0;
    rx_tail = index;
    mmio_write(0x2818u, rx_tail);
    return length;
}
