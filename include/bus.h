#ifndef BUS_H
#define BUS_H

#include "dram.h"
#include "uart.h"

typedef struct {
    DRAM dram; // The bus holds our physical memory module
    UART uart;
} Bus;

// Central routing channels for any CPU read or write request
uint32_t bus_read(Bus *bus, uint32_t addr, uint32_t size);
void bus_write(Bus *bus, uint32_t addr, uint32_t size, uint32_t value);

#endif
