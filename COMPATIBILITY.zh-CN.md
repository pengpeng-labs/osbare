# 兼容性

[English](COMPATIBILITY.md)

osbare 0.1.2 支持通过 Multiboot v1 进入的 QEMU `x86_64` machine。发布测试
使用 legacy 8259 PIC、8254 PIT、PS/2 keyboard、16550-compatible COM1、VGA
text memory、CMOS RTC、IDE/ATA PIO 和 Intel 82540EM/e1000 模拟设备。

x86-64 合同包含确定性的 x87 与 SSE2 初始化，并保证它发生在进入 C 或 pplang
代码之前。

外层 Multiboot 镜像会实体化包括 BSS 在内的完整内层内核运行区，因此 boot
module 必须位于 `__kernel_end` 或其后。发布测试使用 1 MiB BSS guard 与
5 MiB module 验证该合同。

真机、UEFI、ACPI、APIC、SMP、AHCI、NVMe、virtio 和 ARM64 不属于该兼容性
合同。增加新平台时必须独立实现并测试同一 ABI，不能把平台条件泄漏到 oscore
或 ossh。
