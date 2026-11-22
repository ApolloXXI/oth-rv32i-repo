#include "../include/uart.h"
#include <stdint.h>
#include <stdio.h>

// Initializes the UART hardware state
void uart_init(UART *uart) {
    uart->transmission_buffer = 0;
    uart->reception_buffer = 0;
}

// UML Method: Validates if hardware is clear and the system is actively running
bool is_ready(bool is_cpu_running) {
    // Situation 1: If the CPU is halted or stopped, hardware is not ready
    if (!is_cpu_running) {
        return false;
    }

    // Situation 3: System is running normally and buffer has free space
    return true;
}

// UML Method: Submits a single character to the host display console
void putchar_uart(UART *uart, uint8_t c) {
    uart->transmission_buffer = c;
    putchar(uart->transmission_buffer);
    fflush(stdout);
}

// Intercepts read routing from the System Bus
uint32_t uart_read(UART *uart, uint32_t addr, bool is_cpu_running) {


    if (!is_ready(is_cpu_running)) {
        return 0;
    }

    if (addr == UART_BASE + 0x5) {
        // by convention
        return 0x20;
    }

    // todo could implement fancy decoding of the package
    // see https://www.circuitbasics.com/wp-content/uploads/2016/01/Introduction-to-UART-Packet-Frame-and-Bits-2.png
    // or read https://www.circuitbasics.com/basics-uart-communication/
    return (uint32_t)uart->reception_buffer;
}

// Intercepts write routing from the System Bus
void uart_write(UART *uart, uint32_t addr, uint32_t value) {
    if (addr == UART_BASE) {
        putchar_uart(uart, (uint8_t)(value & 0xFF));
    }
}
