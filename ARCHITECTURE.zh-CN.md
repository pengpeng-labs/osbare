# osbare 架构

[English](ARCHITECTURE.md)

## 职责

osbare 是机制层，不是一个小内核。它把 bootloader、CPU 和设备细节转换成
同步 port 与有界快照。

```text
QEMU / x86-64 / Multiboot / devices
                   |
                osbare
     boot / console / event / device ABI
                   |
                oscore
 allocator / tasks / log / service / capability
                   |
                 ossh
       terminal / workspace / commands
```

依赖方向严格向下。硬件地址和寄存器布局不能进入 oscore；调度与输入策略不能
进入 osbare；ossh 永远不直接导入 osbare。

## 执行边界

上层 pplang 代码运行时关闭可屏蔽中断。oscore 没有可运行任务时调用
`osbare_interrupt_wait`，其 C 实现执行 `sti; hlt; cli`。中断处理只确认
硬件并更新有界平台状态；再次关闭中断后才返回 pplang。

这保留了协作式系统模型，避免 pplang policy 在中断上下文运行，也不依赖未
写入编译器合同的 red-zone 默认行为。同步 CPU exception 被规范化并 fail-stop；
v0.1 不尝试从错误指令恢复。

## 内存所有权

boot snapshot 和 keyboard queue 使用 osbare 固定存储。返回指针在 image
生命周期内有效，消费方只读。block buffer 在同步调用期间由调用方持有。

e1000 不依赖 allocator。调用方先查询 packet memory requirement，再提供一块
在关机前由 osbare 独占借用的 arena。descriptor 和 frame buffer 按显式对齐
和上限从该 arena 中切分。

## 语言所有权

Assembly 只承担 C 与 pplang 不能可移植表达的状态切换；C 负责硬件布局、
volatile DMA 状态和 ABI 参考实现；pplang 提供匹配声明、安全便利 wrapper 和
可执行验收策略。宿主脚本可以使用其他语言，但不进入 image。

语言按每一层要求的机制和验证属性选择，而不是为项目品牌选择。

## 镜像边界

pplc/pptc 生成 pplang relocatable object。osbare 的两阶段 test image 只用于
独立验证组件。后续 ppos 仓库负责组件选择、最终 linker graph、release profile
和 image packaging。

发布的 x86-64 linker script 会在对齐后的 NOLOAD BSS 之后放置一个可加载尾
字节，使外层 Multiboot payload 覆盖直到 `__kernel_end` 的完整运行区。这样
bootloader 不能把 initrd 放到启动栈、固定平台状态或上层 BSS 之上。
