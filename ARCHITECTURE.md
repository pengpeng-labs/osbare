# osbare Architecture

[Simplified Chinese](ARCHITECTURE.zh-CN.md)

## Responsibility

osbare is a mechanism layer, not a small kernel. It translates bootloader,
CPU and device details into synchronous ports and bounded snapshots.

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

The dependency direction is strict. Hardware addresses and register layouts do
not cross into oscore. Scheduling and input policy do not cross into osbare.
ossh never imports osbare directly.

## Execution boundary

Upper-layer pplang code runs with maskable interrupts disabled. When oscore has
no runnable work, it calls `osbare_interrupt_wait`, whose C implementation
executes `sti; hlt; cli`. Interrupt handlers acknowledge hardware and update
only bounded platform state. Control returns to pplang after interrupts are
disabled again.

This preserves the cooperative system model, prevents pplang policy from
running in interrupt context and avoids depending on an undocumented compiler
red-zone setting. Synchronous CPU exceptions are normalized and fail-stop;
v0.1 does not recover from a faulting instruction.

## Memory ownership

Boot snapshots and keyboard queues use fixed osbare-owned storage. Returned
pointers remain valid for the image lifetime and are read-only to consumers.
Block buffers remain caller-owned for the synchronous call.

The e1000 driver has no allocator dependency. The caller queries packet memory
requirements and supplies an arena that remains exclusively borrowed by
osbare until shutdown. Descriptors and frame buffers are carved from this
arena with explicit alignment and bounded sizes.

## Language ownership

Assembly is restricted to state transitions that C and pplang cannot express
portably. C is used for hardware layouts, volatile DMA state and the ABI
reference implementation. pplang provides matching declarations, safe
convenience wrappers and the executable acceptance policy. Build-time scripts
may use host languages but do not enter the image.

No language is selected for branding. It is selected for the mechanism and
verification properties required by that layer.

## Image boundary

pplc and pptc emit the pplang relocatable object. osbare's two-stage test image
exists only to verify the component independently. The ppos repository later
owns component selection, the final linker graph, release profiles and image
packaging.

The published x86-64 linker script ends the flat inner image with a loadable
byte after the aligned NOLOAD BSS. This makes the outer Multiboot payload cover
the complete runtime range through `__kernel_end`; a bootloader cannot place an
initrd over the entry stack, fixed platform state, or upper-layer BSS.
