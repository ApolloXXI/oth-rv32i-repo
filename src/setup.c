#include "../include/cpu.h"
#include "../include/setup.h"
#include "stdio.h"
#include "stdlib.h"
#include "stdint.h"

void initialize(CPU *cpu) {
    cpu_init(cpu);
    dram_init(&cpu->bus.dram);
    uart_init(&cpu->bus.uart);
}

void read_program_file(CPU *cpu, char *filename) {

    // Open the compiled RISC-V executable binary file
    FILE *file = fopen(filename, "rb");
    if (!file) {
        fprintf(stderr, "Error: Could not open binary file %s\n", filename);
        cleanup(cpu);
        exit(1);
    }

    // Read the binary contents directly into our DRAM array starting at index 0 (DRAM_BASE)
    // read_size will keep track of how many bytes were successfully loaded
    size_t read_size = fread(cpu->bus.dram.mem_array, 1, DRAM_SIZE, file);
    fclose(file);
    if (read_size > DRAM_SIZE - SCREEN_BUFFER_SIZE) {
        printf("Screen buffer has been written over.\n");
    }
    printf("Successfully loaded %zu bytes into memory.\n", read_size);
}

void cleanup_reasources(CPU *cpu) {
    dram_free(&cpu->bus.dram);
}


void cleanup(CPU *cpu) {
    cleanup_reasources(cpu);
    free(cpu);
}

void reset(CPU *cpu) {
    cleanup_reasources(cpu);
    initialize(cpu);
}

