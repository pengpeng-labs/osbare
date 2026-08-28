#!/bin/sh
set -eu

archive=${1:-build/libosbare.a}
ar=${AR:-x86_64-elf-ar}
nm=${NM:-x86_64-elf-nm}

members=$(${ar} t "${archive}")
for member in platform.o interrupts.o ata.o e1000.o; do
    printf '%s\n' "${members}" | grep -qx "${member}"
done

symbols=$(${nm} -g --defined-only "${archive}")
for symbol in \
    osbare_entry osbare_console_write osbare_interrupt_wait \
    osbare_entropy_fill osbare_block_read osbare_packet_send; do
    printf '%s\n' "${symbols}" | grep -q " ${symbol}$"
done

echo "OSBARE COMPONENT PASS"
