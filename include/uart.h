#ifndef UART_H
#define UART_H

#include <stdint.h>
#include <stdbool.h>

#define UART_BASE 0x10000000
#define UART_SIZE 0x1000

typedef struct {
    uint8_t reception_buffer;       // data READ
    uint8_t transmission_buffer;    // data WRITE
} UART;

// Methods
void putchar_uart(UART *uart, uint8_t c);
bool is_ready(bool is_cpu_running);

// Bus interface communication channels
void uart_init(UART *uart);
uint32_t uart_read(UART *uart, uint32_t addr, bool is_cpu_running);
void uart_write(UART *uart, uint32_t addr, uint32_t value);

#endif
