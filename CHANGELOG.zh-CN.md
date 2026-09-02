# 变更记录

[English](CHANGELOG.md)

## 0.1.3

- `osbare_interrupt_wait` 返回后保持中断开启。
- 增加 QEMU 回归，证明上层工作期间 PIT IRQ 仍持续投递。

## 0.1.2

- 在外层 Multiboot 镜像中实体化内层内核 BSS 地址范围。
- 防止大型 initrd module 与启动栈及 boot data 重叠。
- 增加 1 MiB BSS guard 与 5 MiB module 的 ELF/QEMU 回归。

## 0.1.1

- 明确进入上层前的确定性 x87 与 SSE2 状态。
- 增加针对 CR0、CR4 和 MXCSR 初始化的 QEMU probe。

## 0.1.0

- 建立 Multiboot v1 到 x86-64 的启动路径。
- 发布 boot、console、event、entropy、RTC、block 和 packet ABI v1。
- 增加 pplang 0.4.0 wrapper 与 pptc 0.4.0 package target。
- 增加 QEMU 平台正向与负向验收。
