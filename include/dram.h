#ifndef DRAM_H
#define DRAM_H

#include <stdint.h>

#define DRAM_SIZE (1024 * 1024 * 128)
#define DRAM_BASE 0x80000000
#define SCREEN_BUFFER_SIZE 0xC00
#define SCREEN_BUFFER_BASE 0x87FFF400

typedef struct {
    uint8_t *mem_array;
    uint32_t mem_size;
} DRAM;

void dram_init(DRAM *dram);
void dram_free(DRAM *dram);

uint32_t read_word(DRAM *dram, uint32_t addr, uint32_t size);
void write_word(DRAM *dram, uint32_t addr, uint32_t size, uint32_t value);

#endif
