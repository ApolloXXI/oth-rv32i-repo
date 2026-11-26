#!/usr/bin/env bash
# Compile a C (.c) or assembly (.s) program into a raw RV32I binary the
# emulator can load.   Usage:  scripts/build-program.sh programs/mygame.c
set -euo pipefail

SRC="${1:?usage: build-program.sh <file.c|file.s>}"
REPO="$(cd "$(dirname "$0")/.." && pwd)"

# Find the RISC-V compiler: use PATH, else the toolchain folder in $RISCV_TOOLCHAIN.
GCC=riscv-none-elf-gcc
if ! command -v $GCC >/dev/null && [ -n "${RISCV_TOOLCHAIN:-}" ]; then
    export PATH="$PATH:$RISCV_TOOLCHAIN/bin"
fi
command -v $GCC >/dev/null ||
    { echo "RISC-V toolchain not found - add its bin/ folder to your PATH"; exit 1; }

FLAGS="-march=rv32i -mabi=ilp32 -nostdlib -nostartfiles -O2"

if [ "${SRC##*.}" = c ]; then
    # C needs the startup file, the linker script, and libgcc (software math).
    $GCC $FLAGS -T "$REPO/programs/link.ld" "$REPO/programs/crt0.s" "$SRC" -lgcc -o "${SRC%.*}.elf"
else
    $GCC $FLAGS -Ttext=0x80000000 "$SRC" -o "${SRC%.*}.elf"
fi

riscv-none-elf-objcopy -O binary "${SRC%.*}.elf" "${SRC%.*}.bin"
echo "built ${SRC%.*}.bin"
