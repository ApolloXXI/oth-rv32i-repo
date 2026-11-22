#include "../include/bus.h"
#include "unity.h"
#include "stdlib.h"

Bus* bus;

void setUp(void) {
    bus = malloc(sizeof(*bus));
    dram_init(&bus->dram);
    uart_init(&bus->uart);
}

void tearDown(void) {
    dram_free(&bus->dram);
}

// Test 1: Verify writing to DRAM base goes to DRAM and returns correctly
void test_bus_dram_routing(void) {
    bus_write(bus, 0x80000000, 32, 0xDEADBEEF);
    TEST_ASSERT_EQUAL_UINT32(0xDEADBEEF, bus_read(bus, 0x80000000, 32));
}

// Test 2: Verify reading UART Status Register (offset +5) returns ready (0x20)
void test_bus_uart_mmio_routing(void) {
    uint32_t uart_status = bus_read(bus, 0x10000005, 32);
    TEST_ASSERT_EQUAL_UINT32(0x20, uart_status);
}

void test_bus_uart_next_value_fetch(void) {
    bus->uart.reception_buffer = 0x72;

    uint32_t uart_read_value = bus_read(bus, 0x10000001, 32);
    TEST_ASSERT_EQUAL_UINT32(0x72, uart_read_value);
}

// Test 3: Unmapped addresses should gracefully fall through and return 0
void test_bus_out_of_bounds(void) {
    uint32_t invalid_addr_data = bus_read(bus, 0x00001000, 32);
    TEST_ASSERT_EQUAL_UINT32(0, invalid_addr_data);
}

int main(void) {
    UNITY_BEGIN();
    
    RUN_TEST(test_bus_dram_routing);
    RUN_TEST(test_bus_uart_mmio_routing);
    RUN_TEST(test_bus_out_of_bounds);
    RUN_TEST(test_bus_uart_next_value_fetch);
    
    return UNITY_END();
}
