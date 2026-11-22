#include "../include/bus.h"

// Inspects the address and routes read requests to the right hardware component
uint32_t bus_read(Bus *bus, uint32_t addr, uint32_t size) {
    // If the address is within our DRAM range, send it to memory
    if (addr >= DRAM_BASE && addr < DRAM_BASE + DRAM_SIZE) {
        return read_word(&bus->dram, addr, size);
    }
    // just read from the UART otherwise
    else if (addr >= UART_BASE) {
        return uart_read(&bus->uart, addr, true);
    }

    // TODO
    // We need to add a 'else if' here later to intercept UART/Terminal addresses
    return 0;
}

// Inspects the address and routes incoming data to the right hardware component
void bus_write(Bus *bus, uint32_t addr, uint32_t size, uint32_t value) {
    // If the address is within our DRAM range, write it to memory
    if (addr >= DRAM_BASE && addr < DRAM_BASE + DRAM_SIZE) {
        write_word(&bus->dram, addr, size, value);
    }
    else if (addr >= UART_BASE && addr < UART_BASE + UART_SIZE) {
        uart_write(&bus->uart, addr, value);
    }
}
