#include "../include/dram.h"

#include <stdio.h>
#include <stdlib.h>

void dram_init(DRAM *dram) {
    dram->mem_size = DRAM_SIZE;
    dram->mem_array = (uint8_t *)malloc(DRAM_SIZE);
    if (!dram->mem_array) {
        fprintf(stderr, "Error: Could not allocate memory for DRAM\n");
        exit(1);
    }
}

void dram_free(DRAM *dram) {
    if (dram->mem_array) {
        free(dram->mem_array);
        dram->mem_array = NULL;
    }
}

// implementation of read_word
uint32_t read_word(DRAM *dram, uint32_t addr, uint32_t size) {
    uint32_t index = addr - DRAM_BASE;

    // Using bitwise logic to assemble bytes out of our mem_array
    switch (size) {
        case 8:
            return dram->mem_array[index];
        case 16:
            return dram->mem_array[index] |
                   (dram->mem_array[index + 1] << 8);
        case 32:
            // Read 4 consecutive bytes and shift them into a single 32-bit word
            return dram->mem_array[index] |
                   (dram->mem_array[index + 1] << 8)  |
                   (dram->mem_array[index + 2] << 16) |
                   (dram->mem_array[index + 3] << 24);
        default:
            return 0;
    }
}

// Concrete implementation of write_word from our UML diagram
void write_word(DRAM *dram, uint32_t addr, uint32_t size, uint32_t value) {
    uint32_t index = addr - DRAM_BASE;

    // Slicing values into 8-bit pieces to store in our sequential mem_array
    switch (size) {
        case 8:
            dram->mem_array[index] = (uint8_t)(value & 0xff);
            break;
        case 16:
            dram->mem_array[index]     = (uint8_t)(value & 0xff);
            dram->mem_array[index + 1] = (uint8_t)((value >> 8) & 0xff);
            break;
        case 32:
            // I added the comments to help understanding my logic, but we can delete later
            // Extracts Byte 0 (no shift needed) and saves it at the starting index
            dram->mem_array[index]     = (uint8_t)(value & 0xff);
            // Shifts right by 1 byte, extracts Byte 1, saves it at index + 1
            dram->mem_array[index + 1] = (uint8_t)((value >> 8) & 0xff);
            // Shifts right by 2 bytes, extracts Byte 2, saves it at index + 2
            dram->mem_array[index + 2] = (uint8_t)((value >> 16) & 0xff);
            // Shifts right by 3 bytes, extracts Byte 2, saves it at index + 3
            dram->mem_array[index + 3] = (uint8_t)((value >> 24) & 0xff);
            break;
    }
}
