# RV32I CPU Emulator

**Authors:** Ricardo Fernandes de Abreu, Emmanuel Mbuse, Adam Oller  
**Module:** Computer Architecture SoSe2026  
**Faculty:** IM Faculty, OTH Regensburg  

An emulator for the RISC-V RV32I base instruction set, written in C. It runs
real programs compiled from C or assembly, including small games, and shows
their output in an SDL3 window.

![The raycaster running on the emulator](docs/raycaster.gif)

## Features

- **Full RV32I base instruction set**, decoded and executed instruction by instruction
- **Memory-mapped bus** routing reads and writes to DRAM (loaded at `0x80000000`) and a UART
- **SDL3 display:** a 64×48 greyscale framebuffer, scaled up and resizable
- **Keyboard input** for the guest programs
- **Step debugger:** run one instruction per Enter and dump all 32 registers and the PC
- **53 unit tests** (Unity) for the instruction decoder and the bus

## Guest programs

The `programs/` folder contains programs written in C or assembly and compiled for RV32I:

| Program | What it is | Controls |
|---|---|---|
| `pong.bin` | Two-player Pong | W/S (left paddle), ↑/↓ (right paddle) |
| `snake.bin` | Snake | WASD or arrow keys |
| `raycaster.bin` | First-person 3D raycaster | W/S or ↑/↓ move, ←/→ turn, A/D strafe |
| `calc.bin` | Calculator, computed live by the CPU | W/S and ↑/↓ change the numbers, ←/→ the operation, A resets |
| `square.bin` | Minimal demo in assembly | WASD moves a block |

In the window, `Q` quits and `Ctrl+R` resets the CPU and reloads the program.
The raycaster runs at about 10 fps: without the M and F extensions, all
multiplication, division and floating-point maths run in software.

## Quick start

Requirements: CMake 3.20+, a C compiler (GCC, Clang or MSVC). SDL3 is fetched automatically.

```sh
cmake -B build
cmake --build build

build/riscv_emulator programs/raycaster.bin          # GUI mode
build/riscv_emulator programs/square.bin --step      # step debugger
```

On Windows the executable is `build\riscv_emulator.exe`.

The `.bin` files are included, so you don't need a RISC-V toolchain to run
them. To build your own programs, install `riscv-none-elf-gcc` and use:

```sh
scripts/build-program.sh programs/pong.c     # → programs/pong.bin
```

See [docs/BUILD.md](docs/BUILD.md) for all build targets, tests and options.

## Tests

```sh
cmake --build build --target run_tests    # CPU decoder (49 tests)
cmake --build build --target test_bus     # bus routing (4 tests)
build/run_tests && build/test_bus
```

## Project structure

```
src/        emulator core: CPU, bus, DRAM, UART, SDL setup
include/    headers
programs/   guest programs (C and assembly), startup code and linker script
scripts/    build script for guest programs
tests/      Unity unit tests
docs/       build documentation
```

## Contributions

All three authors worked across the emulator core. Emmanuel Mbuse wrote the
games (Pong, Snake and the raycaster) and extended the SDL3 display with
greyscale output.
