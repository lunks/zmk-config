#!/bin/sh
# Build the dual mode boot stub. Usage: bootstub/build.sh [out-dir]
# Needs an arm-none-eabi or arm-zephyr-eabi gcc on PATH (CC overrides).
set -eu
here=$(cd "$(dirname "$0")" && pwd)
out=${1:-$here/out}
mkdir -p "$out"

if [ -z "${CC:-}" ]; then
    for c in arm-none-eabi-gcc arm-zephyr-eabi-gcc; do
        command -v "$c" >/dev/null 2>&1 && CC=$c && break
    done
fi
: "${CC:?no ARM gcc found; set CC}"
OBJCOPY=${OBJCOPY:-$(echo "$CC" | sed 's/gcc$/objcopy/')}

"$CC" -mcpu=cortex-m4 -mthumb -Os -ffreestanding -nostdlib -nostartfiles \
    -Wall -Wextra -Werror -T "$here/stub.ld" -o "$out/stub.elf" "$here/stub.c"
"$OBJCOPY" -O binary "$out/stub.elf" "$out/stub.bin"
echo "stub: $(wc -c <"$out/stub.bin") bytes -> $out/stub.bin"
