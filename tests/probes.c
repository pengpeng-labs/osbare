#include <stdint.h>

int32_t osbare_test_vga_prefix(void) {
    static const char expected[] = "OSBARE 0.1";
    const volatile uint16_t *vga = (const volatile uint16_t *)(uintptr_t)0xB8000u;
    for (uint32_t index = 0; index < sizeof(expected) - 1u; ++index) {
        if ((uint8_t)vga[index] != (uint8_t)expected[index]) {
            return -1;
        }
    }
    return 0;
}

