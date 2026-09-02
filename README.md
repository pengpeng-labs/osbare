# osbare

[Simplified Chinese](README.zh-CN.md)

osbare is the bare-metal platform component for ppos. It converts QEMU x86-64
boot and device mechanisms into a bounded, versioned ABI for oscore. It does
not own allocation, scheduling, filesystems, network protocols, terminal
policy, shells or WebAssembly execution.

Version 0.1.3 provides:

- Multiboot v1 bootstrap and the x86-64 long-mode transition;
- deterministic x87 and SSE2 initialization before upper-layer entry;
- bounded memory-region, boot-module and command-line snapshots;
- an inner-image boundary that keeps Multiboot modules beyond kernel BSS;
- raw UART and VGA text output, halt and reboot;
- GDT/IDT setup, normalized exception frames and fail-stop traps;
- legacy PIC, PIT monotonic ticks and PS/2 physical key events;
- a cooperative `sti; hlt` interrupt-wait boundary that returns with IRQs enabled;
- CMOS RTC and fail-closed RDRAND entropy;
- synchronous ATA PIO block access;
- PCI discovery and an e1000 packet port with caller-owned DMA memory.

## Project relationship

```text
ossh -> oscore -> osbare -> QEMU x86-64
```

ossh consumes only oscore services. oscore consumes the pplang wrappers and
POD contracts published by osbare. osbare never imports either upper layer.

## Language boundary

- Assembly owns Multiboot, page tables, long mode and interrupt entry stubs.
- C owns boot parsing, interrupt/device mechanisms and the normative ABI.
- pplang 0.4.0 owns the typed wrapper and integration smoke policy.
- JavaScript and shell scripts perform repository, ELF and QEMU verification.
- Rust and Zig are not linked into the osbare image.

pplang is a first-class systems implementation language, not a requirement to
rewrite architecture mechanisms or mature external components.

## Build and verify

Requirements are pptc 0.4.0, an ELF-capable x86 toolchain, QEMU and OpenBSD
netcat. On macOS the default tool names are from the `x86_64-elf` Homebrew
toolchain. If `pp` resolves to another system utility, pass pptc explicitly:

```sh
make PPTC=/path/to/pptc/target/debug/pp
make PPTC=/path/to/pptc/target/debug/pp component
make PPTC=/path/to/pptc/target/debug/pp verify
```

`make verify` checks both pplang package targets, ELF32/ELF64 layout, a real
Multiboot QEMU boot, memory/module discovery, RTC, RDRAND presence and absence,
ATA write/flush/read, e1000 transmit completion, PIT wakeup, injected PS/2 key
events and an invalid-opcode trap.

The pplang package emits `x86_64-unknown-none` relocatable objects through the
published pplc/pptc 0.4.0 target contract. osbare supplies boot objects and
linker policy only for its self-contained platform tests; final image
composition belongs to ppos.

The consumable native artifacts are `build/boot32.o`, `build/entry64.o` and
`build/libosbare.a`; the versioned C and pplang ABI sources remain in
`include/osbare/platform.h` and `src/platform.pp`.

## Documentation

- [Architecture](ARCHITECTURE.md)
- [ABI](ABI.md)
- [Compatibility](COMPATIBILITY.md)
- [Changelog](CHANGELOG.md)

## License

Licensed under either the Apache License, Version 2.0 or the MIT License, at
your option.
