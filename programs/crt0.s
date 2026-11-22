# ============================================================================
# REQUIRED to build EVERY C program (pong.c, raycaster.c, ...). Do not delete.
# ============================================================================
# Minimal C startup for the RV32I emulator. There is no OS, so nothing sets up
# a stack or calls main() for us -- this file does. Without it, main() runs
# with a garbage stack pointer and crashes on its first local variable.
# `build-program.sh` links this into every .c build (see the -T / crt0 line).
.section .text.start   # placed first by link.ld so _start sits at 0x80000000
.global _start

_start:
    li   sp, 0x87FFF000     # stack top in DRAM, safely below the framebuffer (0x87FFF400)
    jal  ra, main           # run the program

hang:
    j    hang               # main should never return; spin if it does
