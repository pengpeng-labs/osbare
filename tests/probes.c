#include <stdint.h>

extern const unsigned char __kernel_end[];

uint64_t osbare_test_kernel_end(void) {
    return (uint64_t)(uintptr_t)__kernel_end;
}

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

int32_t osbare_test_fpu_state(void) {
    uint64_t cr0;
    uint64_t cr4;
    uint32_t mxcsr;

    __asm__ volatile("mov %%cr0, %0" : "=r"(cr0));
    __asm__ volatile("mov %%cr4, %0" : "=r"(cr4));
    __asm__ volatile("stmxcsr %0" : "=m"(mxcsr));
    if ((cr0 & (1u << 1)) == 0 || (cr0 & ((1u << 2) | (1u << 3))) != 0)
        return -1;
    if ((cr4 & ((1u << 9) | (1u << 10))) != ((1u << 9) | (1u << 10)))
        return -2;
    return mxcsr == 0x1F80u ? 0 : -3;
}
