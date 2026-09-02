#!/bin/sh
set -eu

readelf=${READELF:-x86_64-elf-readelf}
inner=${1:-build/kernel.elf64}
outer=${2:-build/osbare-smoke.elf}

inner_header=$(${readelf} -h "${inner}")
outer_header=$(${readelf} -h "${outer}")
inner_segments=$(${readelf} -lW "${inner}")
outer_segments=$(${readelf} -lW "${outer}")

printf '%s\n' "${inner_header}" | grep -q 'Class:.*ELF64'
printf '%s\n' "${inner_header}" | grep -q 'Entry point address:.*0x200000'
printf '%s\n' "${outer_header}" | grep -q 'Class:.*ELF32'

if printf '%s\n%s\n' "${inner_segments}" "${outer_segments}" \
    | grep -Eq 'LOAD .*RWE'; then
    echo "writable executable load segment" >&2
    exit 1
fi

if ! printf '%s\n' "${inner_segments}" | awk '
    $1 == "LOAD" { count += 1; if ($5 != $6) bad = 1 }
    END { exit !(count > 0 && bad == 0) }
'; then
    echo "inner kernel LOAD file size does not cover runtime memory" >&2
    exit 1
fi

echo "OSBARE ELF PASS"
