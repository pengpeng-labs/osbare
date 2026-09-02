# osbare ABI v1

[Simplified Chinese](ABI.zh-CN.md)

The normative C declarations are in `include/osbare/platform.h`; matching
pplang declarations are in `src/platform.pp`.

The native component artifact is `entry64.o`, `boot32.o` and
`libosbare.a`. oscore supplies `osbare_main`; ppos supplies final image
composition using the published linker scripts.

The linker scripts require the flat inner payload to cover the complete kernel
runtime range through `__kernel_end`. Final image packagers must preserve this
tail; stripping it can make Multiboot modules overlap BSS.

## General rules

- Integers have explicit widths and pointers are represented as `u64` at the
  pplang boundary.
- Structures are little-endian POD layouts mirrored in both languages.
- A negative `int32` is an error, zero is absence/success as documented, and a
  positive value is a byte, sector or item count.
- No call transfers ownership unless the packet-arena contract says so.
- Calls do not allocate and do not retain ordinary caller buffers.

## Boot

`osbare_main(const OsBareBootInfo *)` is the required upper-layer entry. The
boot info, region array, module array and names are osbare-owned immutable
views valid for the image lifetime. Truncation is explicit in `flags`.

## Console and events

Console output is synchronous raw output. `osbare_interrupt_wait` enables
interrupts, halts until an interrupt, and returns with interrupts enabled so
upper-layer work can continue receiving IRQs. `keyboard_poll` returns one physical PS/2
event: scan code, press/release and extended-prefix state. It does not perform
key mapping or text composition.

## Block

The block port is one synchronous ATA device with 512-byte sectors. Read and
write never perform partial success. `flush` completes previously issued
writes before returning success.

## Packet

The packet port is one polling e1000 device. The caller-provided DMA arena must
remain mapped, physically addressable and exclusively borrowed. Send copies
one complete Ethernet frame into driver-owned DMA storage. Receive returns
zero when no frame is available and never partially copies an oversized frame.

## Entropy and time

Entropy succeeds only when CPUID advertises RDRAND and every bounded sample
completes. Partial output is zeroed on sampling failure. RTC returns a validated
UTC-like calendar snapshot; timezone and Unix-time conversion belong upstream.

## x86-64 execution state

Before calling upper-layer code, `entry64` clears CR0.EM and CR0.TS, sets
CR0.MP, sets CR4.OSFXSR and CR4.OSXMMEXCPT, initializes x87, and sets MXCSR to
`0x1F80`. Native components may use baseline x86-64 SSE2 without inheriting
firmware floating-point state.
