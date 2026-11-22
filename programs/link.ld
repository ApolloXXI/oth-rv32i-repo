/* ==========================================================================
 * REQUIRED to build EVERY C program (pong.c, raycaster.c, ...). Do not delete.
 * ==========================================================================
 * The CPU boots at 0x80000000. This script forces _start (crt0's .text.start)
 * to sit exactly there -- otherwise the linker may place main() first and the
 * CPU boots into the middle of the program instead of the startup code.
 * `build-program.sh` passes this to every .c build via -T. */
ENTRY(_start)

SECTIONS
{
    . = 0x80000000;

    .text : {
        *(.text.start)   /* crt0 _start goes first */
        *(.text*)
    }

    .rodata : { *(.rodata*) }
    .data   : { *(.data*) }
    .bss    : { *(.bss*) }
}
