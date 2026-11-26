# Building and running the RV32I emulator

## Prerequisites

- **CMake** 3.20+
- **C compiler** (MSVC, GCC, or Clang)
- **RISC-V toolchain** (`riscv-none-elf-gcc`) — xPack GCC 15.2.0 recommended.
  Install it and add its `bin/` to PATH, or set `RISCV_TOOLCHAIN` to the
  toolchain folder (the build script then adds `$RISCV_TOOLCHAIN/bin`).
- **SDL3** is fetched automatically by CMake (no manual install needed).

---

## Building the emulator

```sh
cmake -B build
cmake --build build
```

Or if using CLion, it builds into `cmake-build-debug/` automatically.

Output: `riscv_emulator.exe` (Windows) or `riscv_emulator` (Linux/macOS) in
the build directory. SDL3.dll is copied next to the exe on Windows.

### Build targets

| Target | What it builds |
|---|---|
| `riscv_emulator` | The emulator (+ SDL3 window) |
| `run_tests` | CPU decoder unit tests (49 tests) |
| `test_bus` | Bus routing unit tests (4 tests) |

```sh
cmake --build build --target run_tests
cmake --build build --target test_bus
```

### Running tests

From the repo root:

```sh
# Using your build directory name:
cmake-build-debug\run_tests.exe
cmake-build-debug\test_bus.exe
```

Or if you used `cmake -B build`:

```sh
build\run_tests.exe       # Windows
build/run_tests           # Linux/macOS
```

Both exit with code 0 if all tests pass.

---

## Building guest programs

The script `scripts/build-program.sh` turns a `.s` or `.c` file into a flat
binary the emulator loads at `0x80000000`.

```sh
# Assembly
scripts/build-program.sh programs/square.s     # → programs/square.bin

# C (links crt0.s + link.ld + libgcc automatically)
scripts/build-program.sh programs/pong.c       # → programs/pong.bin
scripts/build-program.sh programs/raycaster.c  # → programs/raycaster.bin
```

Requires `riscv-none-elf-gcc` on PATH (see prerequisites).

---

## Running guest programs

### GUI mode (SDL window)

```sh
cmake-build-debug\riscv_emulator.exe programs\square.bin
cmake-build-debug\riscv_emulator.exe programs\pong.bin
cmake-build-debug\riscv_emulator.exe programs\raycaster.bin
```

| Program | Controls |
|---|---|
| `square.bin` | WASD to move the 4×4 block |
| `pong.bin` | W/S (left paddle), ↑/↓ (right paddle) |
| `raycaster.bin` | W/S or ↑/↓ move, ←/→ turn, A/D strafe |

### Step debugger (headless, one instruction per Enter)

```sh
cmake-build-debug\riscv_emulator.exe programs\square.bin --step
```

Dumps all 32 registers + PC after each instruction. Press Enter to step one
instruction; type `q` + Enter to quit.

### Quit or restart in GUI

| Key | Action |
|---|---|
| `Q` | Quit (SDL window must have focus) |
| `Ctrl+R` | Reset CPU and reload the program |

---

## What to expect

- The emulator window is 64×48 pixels scaled 10× (640×480 startup, resizable).
- Framebuffer bytes = grayscale brightness (0 = black, 255 = white).
- The raycaster runs at ~10 fps (soft-float tax — no M or F extension).
- All programs loop forever until you quit.
