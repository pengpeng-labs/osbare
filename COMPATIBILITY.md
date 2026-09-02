# Compatibility

[Simplified Chinese](COMPATIBILITY.zh-CN.md)

osbare 0.1.2 supports the QEMU `x86_64` machine reached through Multiboot v1.
The release test profile uses the legacy 8259 PIC, 8254 PIT, PS/2 keyboard,
16550-compatible COM1, VGA text memory, CMOS RTC, IDE/ATA PIO and Intel
82540EM/e1000 emulation.

The x86-64 contract includes deterministic x87 and SSE2 initialization before
control reaches C or pplang code.

The outer Multiboot image materializes the complete inner-kernel runtime range,
including BSS. Boot modules are therefore placed at or beyond `__kernel_end`.
The release profile verifies this contract with a 1 MiB BSS guard and a 5 MiB
module.

Real hardware, UEFI, ACPI, APIC, SMP, AHCI, NVMe, virtio and ARM64 are not part
of this compatibility contract. Adding another platform requires a separately
tested implementation of the same ABI; it must not leak platform conditionals
into oscore or ossh.
