#!/bin/sh
set -eu

image=${1:-build/osbare-smoke.elf}
disk=${2:-build/test-disk.img}
initrd=${3:-build/test-initrd.bin}
qemu=${QEMU:-qemu-system-x86_64}
cpu=${QEMU_CPU:-max}
log=$(mktemp -t osbare-qemu.XXXXXX)
monitor_port=$((40000 + ($$ % 20000)))
pid=
key_sent=0

cleanup() {
    if [ -n "${pid}" ]; then
        kill "${pid}" 2>/dev/null || true
        wait "${pid}" 2>/dev/null || true
    fi
    rm -f "${log}"
}
trap cleanup EXIT INT TERM

"${qemu}" -cpu "${cpu}" -m 128M -kernel "${image}" -initrd "${initrd}" \
    -append "osbare.test=1" \
    -drive "file=${disk},format=raw,if=ide,index=0" -nic user,model=e1000 \
    -display none -serial stdio \
    -monitor "tcp:127.0.0.1:${monitor_port},server=on,wait=off" \
    -no-reboot -no-shutdown >"${log}" 2>&1 &
pid=$!

attempt=0
while [ "${attempt}" -lt 200 ]; do
    if [ "${key_sent}" -eq 0 ] \
        && grep -q "OSBARE WAIT KEYBOARD" "${log}"; then
        printf 'sendkey a\n' | nc -w 1 127.0.0.1 "${monitor_port}" >/dev/null 2>&1 || true
        key_sent=1
    fi
    if grep -q "OSBARE READY" "${log}"; then
        if [ -n "${EXPECTED_ENTROPY:-}" ] \
            && ! grep -q "${EXPECTED_ENTROPY}" "${log}"; then
            cat "${log}" >&2
            exit 1
        fi
        grep "OSBARE" "${log}"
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
echo "osbare smoke timed out" >&2
exit 1
