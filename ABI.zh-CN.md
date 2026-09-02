# osbare ABI v1

[English](ABI.md)

权威 C 声明位于 `include/osbare/platform.h`，匹配的 pplang 声明位于
`src/platform.pp`。

native component artifact 由 `entry64.o`、`boot32.o` 和 `libosbare.a`
组成。oscore 提供 `osbare_main`，ppos 使用发布的 linker script 完成最终 image
composition。

linker script 要求扁平内层 payload 覆盖直到 `__kernel_end` 的完整内核运行
区。最终镜像打包器必须保留该尾部；删除它可能让 Multiboot module 覆盖 BSS。

## 通用规则

- 整数使用显式宽度，pplang 边界中的 pointer 表示为 `u64`。
- struct 是在两种语言中镜像的 little-endian POD 布局。
- 负 `int32` 表示错误；零按具体接口表示不存在或成功；正值表示 byte、sector
  或 item 数量。
- 除 packet arena 合同外，调用不转移所有权。
- 调用不分配内存，也不保留普通调用方 buffer。

## Boot

`osbare_main(const OsBareBootInfo *)` 是上层必须提供的入口。boot info、region
array、module array 与 name 都是 osbare 持有的只读 view，在 image 生命周期内
有效。发生截断时必须通过 `flags` 明确报告。

## Console 与 event

console 是同步 raw output。`osbare_interrupt_wait` 开启中断并 halt 到下一次
中断，返回后仍保持中断开启，使上层工作期间可以继续接收 IRQ。`keyboard_poll`
返回一个物理 PS/2 event：scan code、press/release 和
extended prefix；不负责 keymap 或文字组合。

## Block

block port 是一个同步 ATA 设备，sector 固定为 512 字节。read/write 不返回
部分成功；`flush` 成功前保证先前 write 已完成。

## Packet

packet port 是一个 polling e1000 设备。调用方 DMA arena 必须保持映射、物理
可寻址并由 osbare 独占借用。send 把一个完整 Ethernet frame 复制到驱动 DMA
存储；没有 frame 时 receive 返回零，过大 frame 不做部分复制。

## Entropy 与时间

只有 CPUID 声明 RDRAND 且每次有界采样成功时 entropy 才成功；中途失败会清零
部分输出。RTC 返回经过验证的 UTC-like calendar snapshot；timezone 与 Unix
时间转换属于上层。

## x86-64 执行状态

调用上层代码前，`entry64` 会清除 CR0.EM 与 CR0.TS，设置 CR0.MP、
CR4.OSFXSR 和 CR4.OSXMMEXCPT，初始化 x87，并将 MXCSR 设置为 `0x1F80`。
native component 因此可以使用 x86-64 基线要求的 SSE2，而不继承固件遗留的
浮点状态。
