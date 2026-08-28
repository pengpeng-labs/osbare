#!/bin/sh
set -eu

image=${1:-build/osbare-trap.elf}
qemu=${QEMU:-qemu-system-x86_64}
log=$(mktemp -t osbare-trap.XXXXXX)
pid=

cleanup() {
    if [ -n "${pid}" ]; then
        kill "${pid}" 2>/dev/null || true
        wait "${pid}" 2>/dev/null || true
    fi
    rm -f "${log}"
}
trap cleanup EXIT INT TERM

"${qemu}" -cpu max -m 128M -kernel "${image}" -display none -serial stdio \
    -monitor none -no-reboot -no-shutdown >"${log}" 2>&1 &
pid=$!

attempt=0
while [ "${attempt}" -lt 100 ]; do
    if grep -q "OSBARE TRAP vector=6" "${log}"; then
        grep "OSBARE" "${log}"
        if grep -q "OSBARE TRAP RETURNED" "${log}"; then
            exit 1
        fi
        exit 0
    fi
    if ! kill -0 "${pid}" 2>/dev/null; then
        cat "${log}" >&2
        exit 1
    fi
    attempt=$((attempt + 1))
    sleep 0.05
done

cat "${log}" >&2
echo "osbare trap smoke timed out" >&2
exit 1

