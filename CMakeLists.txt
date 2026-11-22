cmake_minimum_required(VERSION 3.20)
project(RISCV_Emulator C)

set(CMAKE_C_STANDARD 11)

# Prevents external dependencies (like Unity) from treating warnings as hard errors
add_compile_options(-Wno-error)

# Directories definition
include_directories(include)
# include_directories(tests/unity)

# Grouping our simulated hardware subsystems.
# These three blocks represent our core execution loop and physical memory layout.
set(CORE_SOURCES
        src/dram.c
        src/bus.c
        src/cpu.c
)

# Target 1: The Main Emulator
# This compiles our hardware simulation into the final runnable program.
# It boots via main.c and runs instructions through the core hardware pipeline.
add_executable(riscv_emulator
        src/rv32i.c
        src/bus.c
        src/cpu.c
        src/dram.c
        src/setup.c
        src/uart.c
)

include(FetchContent)
FetchContent_Declare(
        SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG release-3.2.4
)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_DOCS OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(SDL3)

target_link_libraries(riscv_emulator PRIVATE SDL3::SDL3)

# Copy SDL3.dll next to the executable so it runs outside CLion too
add_custom_command(TARGET riscv_emulator POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:SDL3::SDL3-shared> $<TARGET_FILE_DIR:riscv_emulator>
)

# Target 3: The Test Suite
# Compiles Unity alongside our hardware dependencies to run the test suite.
add_executable(run_tests
        tests/test_cpu.c
        src/uart.c
        src/setup.c
        ${CORE_SOURCES}
)

# Fetch Unity automatically since it's missing from the folder tree
include(FetchContent)
FetchContent_Declare(
        unity
        GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
        GIT_TAG        v2.5.2
)

set(UNITY_EXTENSION_FIXTURE OFF CACHE BOOL "Disable strict extension flags")
FetchContent_MakeAvailable(unity)
target_link_libraries(run_tests PRIVATE unity)


# Target 4: The Bus Test Suite
add_executable(test_bus
        tests/test_bus.c
        src/uart.c
        src/setup.c
        ${CORE_SOURCES}
)
target_link_libraries(test_bus PRIVATE unity)