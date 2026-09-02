# Changelog

[Simplified Chinese](CHANGELOG.zh-CN.md)

## 0.1.3

- Kept interrupts enabled after `osbare_interrupt_wait` returns.
- Added a QEMU regression proving PIT IRQ delivery continues during upper-layer work.

## 0.1.2

- Materialized the inner-kernel BSS range in the outer Multiboot image.
- Prevented large initrd modules from overlapping the entry stack and boot data.
- Added ELF and QEMU regressions with a 1 MiB BSS guard and 5 MiB module.

## 0.1.1

- Defined deterministic x87 and SSE2 state before upper-layer entry.
- Added a QEMU probe for CR0, CR4, and MXCSR initialization.

## 0.1.0

- Established the Multiboot v1 to x86-64 boot path.
- Published boot, console, event, entropy, RTC, block and packet ABI v1.
- Added the pplang 0.4.0 wrapper and pptc 0.4.0 package targets.
- Added QEMU positive and negative platform verification.
