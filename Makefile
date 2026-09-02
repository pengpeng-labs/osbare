PPTC ?= pp
AS := x86_64-elf-as
CC := x86_64-elf-gcc
LD := x86_64-elf-ld
OBJCOPY := x86_64-elf-objcopy
READELF := x86_64-elf-readelf
AR := x86_64-elf-ar
NM := x86_64-elf-nm
QEMU := qemu-system-x86_64

BUILD := build
TARGET_DIR := target/x86_64-unknown-none/debug/osbare
CFLAGS := -std=c11 -ffreestanding -fno-stack-protector -fno-pic -Os \
	-m64 -mno-red-zone -mcmodel=kernel -mno-mmx -mno-sse -mno-sse2 \
	-Wall -Wextra -Werror -Iinclude
LD_FLAGS := -z noexecstack
C_OBJECTS := $(BUILD)/platform.o $(BUILD)/interrupts.o $(BUILD)/ata.o $(BUILD)/e1000.o

.PHONY: all component check test test-smoke test-trap test-no-entropy test-elf test-component verify clean

all: $(BUILD)/osbare-smoke.elf $(BUILD)/osbare-trap.elf

component: $(BUILD)/boot32.o $(BUILD)/entry64.o $(BUILD)/libosbare.a

check:
	$(PPTC) check --name smoke
	$(PPTC) check --name trap

$(BUILD):
	mkdir -p $(BUILD)

$(TARGET_DIR)/smoke.o: pp.toml src/platform.pp tests/smoke.pp
	$(PPTC) build --name smoke

$(TARGET_DIR)/trap.o: pp.toml src/platform.pp tests/trap.pp
	$(PPTC) build --name trap

$(BUILD)/entry64.o: arch/x86_64/entry64.S | $(BUILD)
	$(AS) --64 $< -o $@

$(BUILD)/boot32.o: arch/x86_64/boot32.S | $(BUILD)
	$(AS) --32 $< -o $@

$(BUILD)/%.o: c/%.c include/osbare/platform.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/probes.o: tests/probes.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/libosbare.a: $(C_OBJECTS)
	$(AR) rcs $@ $^

$(BUILD)/smoke-kernel.elf64: $(BUILD)/entry64.o $(BUILD)/libosbare.a $(BUILD)/probes.o $(TARGET_DIR)/smoke.o arch/x86_64/kernel64.ld
	$(LD) $(LD_FLAGS) -T arch/x86_64/kernel64.ld \
		$(BUILD)/entry64.o $(BUILD)/probes.o $(TARGET_DIR)/smoke.o \
		$(BUILD)/libosbare.a -o $@

$(BUILD)/trap-kernel.elf64: $(BUILD)/entry64.o $(BUILD)/libosbare.a $(TARGET_DIR)/trap.o arch/x86_64/kernel64.ld
	$(LD) $(LD_FLAGS) -T arch/x86_64/kernel64.ld \
		$(BUILD)/entry64.o $(TARGET_DIR)/trap.o $(BUILD)/libosbare.a -o $@

$(BUILD)/%-kernel.bin: $(BUILD)/%-kernel.elf64
	$(OBJCOPY) -O binary $< $@

$(BUILD)/%-kernel.bin.o: $(BUILD)/%-kernel.bin
	$(OBJCOPY) -I binary -O elf32-i386 -B i386 \
		--rename-section .data=.kernel,alloc,load,code,contents $< $@

$(BUILD)/osbare-%.elf: $(BUILD)/boot32.o $(BUILD)/%-kernel.bin.o arch/x86_64/boot32.ld
	$(LD) $(LD_FLAGS) -m elf_i386 -T arch/x86_64/boot32.ld \
		$(BUILD)/boot32.o $(BUILD)/$*-kernel.bin.o -o $@

$(BUILD)/test-disk.img: | $(BUILD)
	dd if=/dev/zero of=$@ bs=1048576 count=1 status=none

$(BUILD)/test-initrd.bin: | $(BUILD)
	dd if=/dev/zero of=$@ bs=1048576 count=5 status=none
	printf 'osbare-large-module-v1' | dd of=$@ conv=notrunc status=none
	printf 'OSBARE_MODULE_END' | dd of=$@ bs=1 seek=5242863 conv=notrunc status=none

test-elf: $(BUILD)/smoke-kernel.elf64 $(BUILD)/osbare-smoke.elf
	READELF=$(READELF) sh tests/check-elf.sh $^

test-component: component
	AR=$(AR) NM=$(NM) sh tests/check-component.sh $(BUILD)/libosbare.a

test-smoke: $(BUILD)/osbare-smoke.elf $(BUILD)/test-disk.img $(BUILD)/test-initrd.bin
	QEMU=$(QEMU) sh tests/run-qemu-smoke.sh $^

test-no-entropy: $(BUILD)/osbare-smoke.elf $(BUILD)/test-disk.img $(BUILD)/test-initrd.bin
	QEMU=$(QEMU) QEMU_CPU=qemu64 EXPECTED_ENTROPY='OSBARE ENTROPY UNAVAILABLE PASS' \
		sh tests/run-qemu-smoke.sh $^

test-trap: $(BUILD)/osbare-trap.elf
	QEMU=$(QEMU) sh tests/run-qemu-trap.sh $<

test: test-smoke test-no-entropy test-trap

verify: check test-component test-elf test
	node tools/check-repository.mjs

clean:
	rm -rf $(BUILD) target
