# 兼容性

[English](COMPATIBILITY.md)

osbare 0.1.0 支持通过 Multiboot v1 进入的 QEMU `x86_64` machine。发布测试
使用 legacy 8259 PIC、8254 PIT、PS/2 keyboard、16550-compatible COM1、VGA
text memory、CMOS RTC、IDE/ATA PIO 和 Intel 82540EM/e1000 模拟设备。

真机、UEFI、ACPI、APIC、SMP、AHCI、NVMe、virtio 和 ARM64 不属于该兼容性
合同。增加新平台时必须独立实现并测试同一 ABI，不能把平台条件泄漏到 oscore
或 ossh。

