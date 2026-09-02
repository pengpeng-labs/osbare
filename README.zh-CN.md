# osbare

[English](README.md)

osbare 是 ppos 的裸机平台组件，把 QEMU x86-64 的启动和设备机制转换成供
oscore 使用的有界、版本化 ABI。它不负责内存分配、调度、文件系统、网络
协议、终端策略、Shell 或 WebAssembly 执行。

0.1.3 提供：

- Multiboot v1 启动和 x86-64 long mode 切换；
- 进入上层前完成确定性的 x87 与 SSE2 初始化；
- 有界 memory-region、boot-module 和 command-line 快照；
- 保证 Multiboot module 位于内核 BSS 之后的内层镜像边界；
- UART 与 VGA raw text、halt 和 reboot；
- GDT/IDT、规范化 exception frame 和 fail-stop trap；
- legacy PIC、PIT 单调时钟和 PS/2 物理按键事件；
- 返回时保持 IRQ 开启的协作式 `sti; hlt` interrupt-wait 边界；
- CMOS RTC 与 fail-closed RDRAND entropy；
- 同步 ATA PIO block port；
- PCI 枚举和使用调用方 DMA 内存的 e1000 packet port。

## 项目关系

```text
ossh -> oscore -> osbare -> QEMU x86-64
```

ossh 只消费 oscore service；oscore 消费 osbare 发布的 pplang wrapper 和 POD
合同；osbare 不导入任何上层项目。

## 语言边界

- Assembly 负责 Multiboot、页表、long mode 和中断入口。
- C 负责 boot 解析、中断/设备机制和权威 ABI。
- pplang 0.4.0 负责 typed wrapper 与集成 smoke 策略。
- JavaScript 和 Shell 负责仓库、ELF 与 QEMU 验收。
- Rust 和 Zig 不链接进 osbare image。

pplang 是一等系统实现语言，但不强迫体系结构机制或成熟外部组件全部重写。

## 构建与验证

需要 pptc 0.4.0、可生成 ELF 的 x86 工具链、QEMU 和 OpenBSD netcat。macOS
默认使用 Homebrew `x86_64-elf` 工具链。如果系统中的 `pp` 是其他同名工具，
需要显式指定 pptc：

```sh
make PPTC=/path/to/pptc/target/debug/pp
make PPTC=/path/to/pptc/target/debug/pp component
make PPTC=/path/to/pptc/target/debug/pp verify
```

`make verify` 检查两个 pplang package target、ELF32/ELF64 布局、真实
Multiboot QEMU 启动、memory/module 发现、RTC、RDRAND 存在与缺失路径、ATA
写入/flush/读取、e1000 TX completion、PIT 唤醒、注入的 PS/2 按键，以及
invalid-opcode trap。

pplang package 通过 pplc/pptc 0.4.0 的正式 target 合同生成
`x86_64-unknown-none` relocatable object。osbare 只为独立平台测试提供 boot
object 和链接策略；最终 image composition 属于 ppos。

可消费的 native artifact 是 `build/boot32.o`、`build/entry64.o` 和
`build/libosbare.a`；版本化 C/pplang ABI 源码分别位于
`include/osbare/platform.h` 与 `src/platform.pp`。

## 文档

- [架构](ARCHITECTURE.zh-CN.md)
- [ABI](ABI.zh-CN.md)
- [兼容性](COMPATIBILITY.zh-CN.md)
- [变更记录](CHANGELOG.zh-CN.md)

## 许可证

代码可在 Apache License 2.0 或 MIT License 中任选其一使用。
