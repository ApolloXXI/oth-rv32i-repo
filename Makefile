# for including unity
emulator := rv32i
CFLAGS ?= -I./include -std=c11 -O2 -Wall -Wextra
debug_flags := -I./include -std=c11 -Wall -Wextra -g -O0 -fsanitize=address -fno-omit-frame-pointer
test_packages := $(shell pkg-config --cflags unity 2>/dev/null)
run_packages := $(shell pkg-config --cflags sdl3 2>/dev/null)
test_libs := $(shell pkg-config --libs unity 2>/dev/null)
run_libs := $(shell pkg-config --libs sdl3 2>/dev/null)
all_srcs := $(wildcard src/*.c)
test_srcs := $(filter-out src/$(emulator).c,$(wildcard src/*.c))


run:
	@printf "TODO: generate file rv32i using the right compile flags and targets, creating an executable as a result\n"
	gcc $(CFLAGS) $(run_packages) $(all_srcs) -o $(emulator) $(run_libs)
	@printf "Done\n"

clean:
	@printf "Deleting file rv32i...\n"
	rm -f rv32i
	rm -f test
	rm -f test_bus
	rm -f debug
	@printf "Done\n"

test:
	@printf "Creating test executable...\n"
	gcc $(CFLAGS) $(test_packages) $(test_srcs) ./tests/test_cpu.c -o $@ $(test_libs)
	@printf "Done\n"

test_bus:
	@printf "Creating test_bus executable...\n"
	gcc $(CFLAGS) $(test_packages) $(test_srcs) ./tests/test_bus.c -o $@ $(test_libs)
	@printf "Done\n"

debug:
	@printf "Creating debug executables...\n"
	gcc $(debug_flags) $(run_packages) $(all_srcs) -o $(emulator) $(run_libs)
	gcc $(debug_flags) $(test_packages) $(test_srcs) ./tests/test_cpu.c -o $@ $(test_libs)
	gcc $(debug_flags) $(test_packages) $(test_srcs) ./tests/test_bus.c -o $@ $(test_libs)
	@printf "Done\n"


