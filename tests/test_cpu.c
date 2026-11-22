#include "../include/cpu.h"
#include "../include/setup.h"
#include "stdlib.h"
#include "unity.h"
#include "stdint.h"

CPU *cpu;

void setUp() {
    cpu = malloc(sizeof(*cpu));
    initialize(cpu);
}
void tearDown() {
    cleanup(cpu);
}

void it_should_create_cpu(void) {
    TEST_ASSERT_EQUAL_INT32(2147483648, cpu->pc);
    TEST_ASSERT_TRUE(!cpu->halt);
    for (int i = 0; i < 32; i++) {
        TEST_ASSERT_EQUAL_INT(0, cpu->regs[i]);
    }
    TEST_ASSERT_EQUAL_INT32(134217728, cpu->bus.dram.mem_size);
    for (uint32_t i = 0; i < cpu->bus.dram.mem_size; i++) {
        TEST_ASSERT_EQUAL_INT(0, cpu->bus.dram.mem_array[i]);
    }
    TEST_ASSERT_EQUAL_INT(0, cpu->bus.uart.transmission_buffer);
}

void it_should_read_basic_file(void) {
    read_program_file(cpu, "./tests/test_program");
    for (int i = 0; i < 10; i++) {
        TEST_ASSERT_EQUAL_INT(48 + i, cpu->bus.dram.mem_array[i]);
    }
}

// ***************** Instruction Testing ********************** //


// ****** LUI
void it_executes_lui_and_should_not_overwrite_x0(void) {
    int32_t instruction = 0x76543037;
    int32_t expected = 0;
    decode(cpu, instruction);

    for (int i = 0; i < 32; i++) {
        TEST_ASSERT_EQUAL_INT32(expected, cpu->regs[i]);
    }
}

void it_executes_lui_and_should_write_to_x1(void) {
    int32_t instruction = (0x76543 << 12) + (1 << 7) + 0x37;
    int32_t expected = 0x76543 << 12;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(expected, cpu->regs[1]);

    int32_t instruction2 = (0x1010 << 12) + (1 << 7) + 0x37;
    int32_t expected2 = 0x1010 << 12;
    decode(cpu, instruction2);

    TEST_ASSERT_EQUAL_INT32(expected2, cpu->regs[1]);
}

void it_executes_lui_and_should_write_to_all_regs(void) {
    srand(2026);
    int size = 32;
    int32_t array[32];
    for (int i = 0; i < size; i++) {
        array[i] = rand() % 0x100000;
        // printf("Reg %d: %d\n", i, array[i]);
    }
    array[0] = 0;

    int32_t instruction, expected;
    for (int32_t i = 1; i < 32; i++) {
        instruction = (array[i] << 12) + (i << 7) + 0x37;
        decode(cpu, instruction);
    }

    for (int32_t i = 0; i < 32; i++) {
        // printf("Reg %d: %d\n", i, cpu->regs[i]);
        expected = array[i] << 12;
        TEST_ASSERT_EQUAL_INT32(expected, cpu->regs[i]);
    }
}

void it_executes_lui_and_should_handle_negative_imm(void) {
    int32_t instruction = (0xfdcba << 12) + (1 << 7) + 0x37;
    int32_t expected = -0x2346000;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(expected, cpu->regs[1]);
}

// ****** AUIPC
void it_executes_auipc_and_should_not_write_to_xX_or_add_to_pc(void) {
    int32_t instruction = (0x69 << 12) + (0 << 7) + 0x17;
    cpu->pc = 0x321;
    decode(cpu, instruction);

    for (uint32_t i = 0; i < 32; i++) {
        TEST_ASSERT_EQUAL_INT32(0, cpu->regs[i]);
    }
    TEST_ASSERT_EQUAL_INT32(0x321, cpu->pc);
}

void it_executes_auipc_and_should_write_to_x1(void) {
    // decode() runs after step() would have advanced pc, so AUIPC uses (pc - 4)
    int32_t instruction = (0x76543 << 12) + (1 << 7) + 0x17;
    int32_t expected = (0x76543 << 12) + 0x420 - 4;
    cpu->pc = 0x420;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(expected, cpu->regs[1]);

    int32_t instruction2 = (0x1010 << 12) + (1 << 7) + 0x17;
    int32_t expected2 = (0x1010 << 12) + 0x420 - 4;
    decode(cpu, instruction2);

    TEST_ASSERT_EQUAL_INT32(expected2, cpu->regs[1]);
}

void it_executes_auipc_and_should_write_to_all_regs(void) {
    srand(2026);
    int size = 32;
    int32_t array[32];
    for (int i = 0; i < size; i++) {
        array[i] = rand() % 0x100000;
        // printf("Reg %d: %d\n", i, array[i]);
    }
    array[0] = 0;
    cpu->pc = 0x123;

    int32_t instruction, expected;
    for (uint32_t i = 1; i < 32; i++) {
        instruction = (array[i] << 12) + (i << 7) + 0x17;
        decode(cpu, instruction);
    }

    TEST_ASSERT_EQUAL_INT32(0, cpu->regs[0]);
    for (uint32_t i = 1; i < 32; i++) {
        // printf("Reg %d: %d\n", i, cpu->regs[i]);
        expected = (array[i] << 12) + 0x123 - 4; // AUIPC uses pc-4 (step pre-advances pc)
        TEST_ASSERT_EQUAL_INT32(expected, cpu->regs[i]);
    }
}

// ******* ADDI
void it_executes_addi_with_positive_numbers(void) {
    cpu->regs[2] = 1;
    int32_t instruction = (0x123 << 20) + (2 << 15) + (1 << 7) + 0x13;
    int32_t expected = 0x124;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(expected, cpu->regs[1]);
}

void it_executes_addi_with_negative_numbers(void) {
    cpu->regs[2] = -1;
    int32_t instruction = (0xfff << 20) + (2 << 15) + (1 << 7) + 0x13;
    int32_t expected = -2;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(expected, cpu->regs[1]);
}

void it_executes_addi_and_should_handle_overflow(void) {
    cpu->regs[2] = 0x111;
    int32_t instruction = (0xfff << 20) + (2 << 15) + (1 << 7) + 0x13;
    int32_t expected = 0x110;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(expected, cpu->regs[1]);
}

// ****** SLTI
void it_executes_slti(void) {
    int32_t instruction;

    cpu->regs[2] = 1;
    instruction = (0x123 << 20) + (2 << 15) + (2 << 12) + (1 << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(1, cpu->regs[1]);

    cpu->regs[2] = -0xF0612;
    instruction = (0x123 << 20) + (2 << 15) + (2 << 12) + (1 << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(1, cpu->regs[1]);

    cpu->regs[2] = 0x122;
    instruction = (0x123 << 20) + (2 << 15) + (2 << 12) + (1 << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(1, cpu->regs[1]);

    cpu->regs[2] = 0x123;
    instruction = (0x123 << 20) + (2 << 15) + (2 << 12) + (1 << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0, cpu->regs[1]);

    cpu->regs[2] = 0x124;
    instruction = (0x123 << 20) + (2 << 15) + (2 << 12) + (1 << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0, cpu->regs[1]);
}


// ****** SLTIU
void it_executes_sltiu(void) {
    int32_t instruction;
    uint8_t rs1 = 2, rd = 1, funx = 3;

    cpu->regs[2] = 1;
    instruction = (0x123 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(1, cpu->regs[1]);

    cpu->regs[2] = -0xF0612;
    instruction = (0x123 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13; 
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0, cpu->regs[1]);

    cpu->regs[2] = -1;
    instruction = (0x123 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0, cpu->regs[1]);

    cpu->regs[2] = -2;
    instruction = (0xFFF << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0, cpu->regs[1]);

    cpu->regs[2] = 0x123;
    instruction = (-0x1 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13; 
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(1, cpu->regs[1]);

    cpu->regs[2] = 0x123;
    instruction = (0x123 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0, cpu->regs[1]);

    cpu->regs[2] = 0x124;
    instruction = (0x123 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0, cpu->regs[1]);
}


// ******** XORI
void it_executes_xori(void) {
    int32_t instruction;
    uint8_t rs1 = 2, rd = 1, funx = 4;

    cpu->regs[rs1] = 0xaaaaaaaa;
    instruction = (-0x1 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x55555555, cpu->regs[rd]);

    cpu->regs[rs1] = 0b1010;
    instruction = (0b1010 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0, cpu->regs[rd]);

    cpu->regs[rs1] = 0xffffffba;
    instruction = (0xf00 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0xba, cpu->regs[rd]);
}

// ***** ORI
void it_executes_ori() {
    int32_t instruction;
    uint8_t rs1 = 2, rd = 1, funx = 6;

    cpu->regs[rs1] = 0xff;
    instruction = (0xf00 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0xffffffff, cpu->regs[rd]);

    cpu->regs[rs1] = 0x8b;
    instruction = (0x6 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x8f, cpu->regs[rd]);
}

// ***** ANDI
void it_executes_andi() {
    int32_t instruction;
    uint8_t rs1 = 2, rd = 1, funx = 7;

    cpu->regs[rs1] = 0xff;
    instruction = (0xf00 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x0, cpu->regs[rd]);

    cpu->regs[rs1] = -1;
    instruction = (0xf00 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0xffffff00, cpu->regs[rd]);

    cpu->regs[rs1] = 0b1110001;
    instruction = (0b1010011 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0b1010001, cpu->regs[rd]);

    cpu->regs[rs1] = 0b1110001;
    instruction = (0x0 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0, cpu->regs[rd]);
}

// ***** SLLI
void it_executes_slli() {
    int32_t instruction;
    uint8_t rs1 = 2, rd = 1, funx = 1;

    cpu->regs[rs1] = 0xff;
    instruction = (0b00011 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x7f8, cpu->regs[rd]);

    cpu->regs[rs1] = -0x1;
    instruction = (0b00001 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(-2, cpu->regs[rd]);

    cpu->regs[rs1] = 0x1;
    instruction = (0b11111 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(-0x80000000, cpu->regs[rd]);

    cpu->regs[rs1] = 0x1;
    instruction = (0b11000 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x1000000, cpu->regs[rd]);
}

void it_executes_slli_and_should_not_halt_when_7th_top_bit_set() {
    int32_t instruction;
    uint8_t rs1 = 2, rd = 1, funx = 1;

    cpu->regs[rs1] = 0x1;
    instruction = (0b111000 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x1000000, cpu->regs[rd]);
    TEST_ASSERT_TRUE(cpu->halt == false);
}

void it_executes_slli_and_should_halt_when_6_top_bits_set() {
    int32_t instruction;
    uint8_t rs1 = 2, rd = 1, funx = 1;

    cpu->regs[rd] = 0x0;
    cpu->regs[rs1] = 0x1;
    instruction = (0b10101000111 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0, cpu->regs[rd]);
    TEST_ASSERT_TRUE(cpu->halt);
}


// ***** SRLI
void it_executes_srli() {
    int32_t instruction;
    uint8_t rs1 = 2, rd = 1, funx = 5;

    cpu->regs[rs1] = -1;
    instruction = (0b00011 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x1fffffff, cpu->regs[rd]);

    cpu->regs[rs1] = 5;
    instruction = (1 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x2, cpu->regs[rd]);

    cpu->regs[rs1] = 1;
    instruction = (1 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0, cpu->regs[rd]);

    cpu->regs[rs1] = 0x101212;
    instruction = (31 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0, cpu->regs[rd]);

    cpu->regs[rs1] = 0x47;
    instruction = (2 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x11, cpu->regs[rd]);
}

void it_executes_srli_and_should_not_halt_when_7th_top_bit_set() {
    int32_t instruction;
    uint8_t rs1 = 2, rd = 1, funx = 5;

    cpu->regs[rs1] = 0x1ffffff;
    instruction = (0b111000 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x1, cpu->regs[rd]);
    TEST_ASSERT_TRUE(cpu->halt == false);
}

void it_executes_srli_and_should_halt_when_6_top_bits_set() {
    int32_t instruction;
    uint8_t rs1 = 2, rd = 1, funx = 5;

    cpu->regs[rd] = 0x1029312;
    cpu->regs[rs1] = 0xffff;
    instruction = (0b10101000111 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x1029312, cpu->regs[rd]);
    TEST_ASSERT_TRUE(cpu->halt);
}

// ******* SRAI
void it_executes_srai() {
    int32_t instruction;
    uint8_t rs1 = 2, rd = 1, funx = 5;

    cpu->regs[rs1] = -1;
    instruction = (1 << 30) + (0x1f << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(-0x1, cpu->regs[rd]);

    cpu->regs[rs1] = 0xabc;
    instruction = (1 << 30) + (0x3 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x157, cpu->regs[rd]);

    cpu->regs[rs1] = 0xabc;
    instruction = (1 << 30) + (31 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0, cpu->regs[rd]);

    // noop
    cpu->regs[rs1] = 0xabc;
    instruction = (1 << 30) + (0 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0xabc, cpu->regs[rd]);
}

void it_executes_srai_repetitively() {
    int32_t instruction;
    uint8_t rs1 = 1, rd = 1, funx = 5;
    cpu->regs[rs1] = 0x16;
    instruction = (1 << 30) + (1 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;

    decode(cpu, instruction);
    TEST_ASSERT_EQUAL_INT32(0xb, cpu->regs[rd]);

    decode(cpu, instruction);
    TEST_ASSERT_EQUAL_INT32(0x5, cpu->regs[rd]);

    decode(cpu, instruction);
    TEST_ASSERT_EQUAL_INT32(0x2, cpu->regs[rd]);

    decode(cpu, instruction);
    TEST_ASSERT_EQUAL_INT32(0x1, cpu->regs[rd]);

    decode(cpu, instruction);
    TEST_ASSERT_EQUAL_INT32(0, cpu->regs[rd]);
}

void it_executes_srai_and_should_not_halt_when_7th_top_bit_set() {
    int32_t instruction;
    uint8_t rs1 = 2, rd = 1, funx = 5;

    cpu->regs[rs1] = -0x1;
    instruction = (1 << 30) + (0b111000 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(-0x1, cpu->regs[rd]);
    TEST_ASSERT_TRUE(cpu->halt == false);
}

void it_executes_srai_and_should_halt_when_6_top_bits_set() {
    int32_t instruction;
    uint8_t rs1 = 2, rd = 1, funx = 5;

    cpu->regs[rd] = 0x1029312;
    cpu->regs[rs1] = 0xffff;
    instruction = (11 << 30) + (0b111000 << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + 0x13;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x1029312, cpu->regs[rd]);
    TEST_ASSERT_TRUE(cpu->halt);
}

// ***** LB
void it_executes_lb() {
    int32_t instruction;
    int16_t offset; // 12 bit
    uint8_t rs1 = 2, rd = 1, funx = 0, opcode = 0x3;

    cpu->bus.dram.mem_array[0] = 0x1;
    cpu->bus.dram.mem_array[1] = 0x8;
    cpu->bus.dram.mem_array[2] = 0x7f;
    cpu->bus.dram.mem_array[3] = 0x80;
    cpu->bus.dram.mem_array[4] = 0xa3;

    cpu->regs[rs1] = DRAM_BASE;
    offset = 0;
    instruction = (offset << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x1, cpu->regs[rd]);

    cpu->regs[rs1] = DRAM_BASE;
    offset = 1;
    instruction = (offset << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x8, cpu->regs[rd]);

    cpu->regs[rs1] = DRAM_BASE;
    offset = 2;
    instruction = (offset << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x7f, cpu->regs[rd]);

    cpu->regs[rs1] = DRAM_BASE;
    offset = 3;
    instruction = (offset << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(-0x80, cpu->regs[rd]);

    cpu->regs[rs1] = DRAM_BASE;
    offset = 4;
    instruction = (offset << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(-0x5d, cpu->regs[rd]);

    cpu->regs[rs1] = DRAM_BASE + 2;
    offset = -1;
    instruction = (offset << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x8, cpu->regs[rd]);
}

// ***** LH
void it_executes_lh() {
    int32_t instruction;
    int16_t offset; // 12 bit
    uint8_t rs1 = 2, rd = 1, funx = 1, opcode = 0x3;

    cpu->bus.dram.mem_array[0] = 0x5;
    cpu->bus.dram.mem_array[1] = 0x9;
    cpu->bus.dram.mem_array[2] = 0x32;
    cpu->bus.dram.mem_array[3] = 0xa9;
    cpu->bus.dram.mem_array[4] = 0xaa;
    cpu->bus.dram.mem_array[5] = 0x7b;
    cpu->bus.dram.mem_array[6] = 0xff;
    cpu->bus.dram.mem_array[7] = 0xff;

    cpu->regs[rs1] = DRAM_BASE;
    offset = 0;
    instruction = (offset << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x905, cpu->regs[rd]);

    cpu->regs[rs1] = DRAM_BASE;
    offset = 2;
    instruction = (offset << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(-0x56ce, cpu->regs[rd]);

    cpu->regs[rs1] = DRAM_BASE;
    offset = 6;
    instruction = (offset << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(-1, cpu->regs[rd]);

    cpu->regs[rs1] = DRAM_BASE + 100;
    offset = -96;
    instruction = (offset << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x7baa, cpu->regs[rd]);
}


// ****** LW
void it_executes_lw() {
    int32_t instruction;
    int16_t offset; // 12 bit
    uint8_t rs1 = 2, rd = 1, funx = 2, opcode = 0x3;

    cpu->bus.dram.mem_array[0] = 0x5;
    cpu->bus.dram.mem_array[1] = 0x9;
    cpu->bus.dram.mem_array[2] = 0x32;
    cpu->bus.dram.mem_array[3] = 0xa9;
    cpu->bus.dram.mem_array[4] = 0xaa;
    cpu->bus.dram.mem_array[5] = 0x7b;
    cpu->bus.dram.mem_array[6] = 0xff;
    cpu->bus.dram.mem_array[7] = 0xf0;

    cpu->regs[rs1] = DRAM_BASE;
    offset = 0;
    instruction = (offset << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0xa9320905, cpu->regs[rd]);

    cpu->regs[rs1] = DRAM_BASE;
    offset = 4;
    instruction = (offset << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(-0xf008456, cpu->regs[rd]);

    cpu->regs[rs1] = DRAM_BASE + 100;
    offset = -96;
    instruction = (offset << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(-0xf008456, cpu->regs[rd]);
}

// ****** LBU
void it_executes_lbu() {
    int32_t instruction;
    int16_t offset; // 12 bit
    uint8_t rs1 = 2, rd = 1, funx = 4, opcode = 0x3;

    cpu->bus.dram.mem_array[0] = 0x5;
    cpu->bus.dram.mem_array[1] = 0xa9;
    cpu->bus.dram.mem_array[2] = 0x69;

    cpu->regs[rs1] = DRAM_BASE;
    offset = 0;
    instruction = (offset << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x5, cpu->regs[rd]);

    cpu->regs[rs1] = DRAM_BASE;
    offset = 1;
    instruction = (offset << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0xa9, cpu->regs[rd]);

    cpu->regs[rs1] = DRAM_BASE + 5;
    offset = -3;
    instruction = (offset << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x69, cpu->regs[rd]);
}

// ****** LHU
void it_executes_lhu() {
    int32_t instruction;
    int16_t offset; // 12 bit
    uint8_t rs1 = 2, rd = 1, funx = 5, opcode = 0x3;

    cpu->bus.dram.mem_array[0] = 0x51;
    cpu->bus.dram.mem_array[1] = 0x6d;
    cpu->bus.dram.mem_array[2] = 0x32;
    cpu->bus.dram.mem_array[3] = 0xa9;
    cpu->bus.dram.mem_array[4] = 0x6e;
    cpu->bus.dram.mem_array[5] = 0xd3;

    cpu->regs[rs1] = DRAM_BASE;
    offset = 0;
    instruction = (offset << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0x6d51, cpu->regs[rd]);

    cpu->regs[rs1] = DRAM_BASE;
    offset = 2;
    instruction = (offset << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0xa932, cpu->regs[rd]);

    cpu->regs[rs1] = DRAM_BASE + 10;
    offset = -6;
    instruction = (offset << 20) + (rs1 << 15) + (funx << 12) + (rd << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT32(0xd36e, cpu->regs[rd]);
}

// ****** SB
void it_executes_sb() {
    int32_t instruction;
    int16_t offset; // 12 bit
    uint8_t rs1 = 2, rs2 = 3, funx = 0, opcode = 0x23;

    cpu->bus.dram.mem_array[0] = 0x51;
    cpu->bus.dram.mem_array[1] = 0x6d;

    cpu->regs[rs1] = DRAM_BASE;
    cpu->regs[rs2] = 0xabcdef98;
    offset = 0;
    instruction =
        ((offset >> 5) << 25) + (rs2 << 20) + (rs1 << 15) +
        (funx << 12) + ((offset & 0x1f) << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT8(0x98, cpu->bus.dram.mem_array[0]);
    TEST_ASSERT_EQUAL_INT8(0x6d, cpu->bus.dram.mem_array[1]);

    cpu->regs[rs1] = DRAM_BASE + 5;
    cpu->regs[rs2] = 0x11111111;
    offset = -1;
    instruction =
        ((offset >> 5) << 25) + (rs2 << 20) + (rs1 << 15) +
        (funx << 12) + ((offset & 0x1f) << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT8(0x11, cpu->bus.dram.mem_array[4]);
}

// ****** SH
void it_executes_sh() {
    int32_t instruction;
    int16_t offset; // 12 bit
    uint8_t rs1 = 2, rs2 = 3, funx = 1, opcode = 0x23;

    cpu->bus.dram.mem_array[0] = 0x51;
    cpu->bus.dram.mem_array[1] = 0x6d;
    cpu->bus.dram.mem_array[2] = 0x12;

    cpu->regs[rs1] = DRAM_BASE;
    cpu->regs[rs2] = 0xabcdef98;
    offset = 0;
    instruction =
        ((offset >> 5) << 25) + (rs2 << 20) + (rs1 << 15) +
        (funx << 12) + ((offset & 0x1f) << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT8(0x98, cpu->bus.dram.mem_array[0]);
    TEST_ASSERT_EQUAL_INT8(0xef, cpu->bus.dram.mem_array[1]);
    TEST_ASSERT_EQUAL_INT8(0x12, cpu->bus.dram.mem_array[2]);

    cpu->regs[rs1] = DRAM_BASE + 5;
    cpu->regs[rs2] = 0x11112211;
    offset = -3;
    instruction =
        ((offset >> 5) << 25) + (rs2 << 20) + (rs1 << 15) +
        (funx << 12) + ((offset & 0x1f) << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT8(0x11, cpu->bus.dram.mem_array[2]);
    TEST_ASSERT_EQUAL_INT8(0x22, cpu->bus.dram.mem_array[3]);
}

void it_does_not_execute_sh_because_misaligned() {
    int32_t instruction;
    int16_t offset; // 12 bit
    uint8_t rs1 = 2, rs2 = 3, funx = 1, opcode = 0x23;

    cpu->bus.dram.mem_array[0] = 0x23;
    cpu->bus.dram.mem_array[1] = 0x48;
    cpu->bus.dram.mem_array[2] = 0xde;

    cpu->regs[rs1] = DRAM_BASE;
    cpu->regs[rs2] = 0xabcdef98;
    offset = 1; // misaligned
    instruction =
        ((offset >> 5) << 25) + (rs2 << 20) + (rs1 << 15) +
        (funx << 12) + ((offset & 0x1f) << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT8(0x23, cpu->bus.dram.mem_array[0]);
    TEST_ASSERT_EQUAL_INT8(0x48, cpu->bus.dram.mem_array[1]);
    TEST_ASSERT_EQUAL_INT8(0xde, cpu->bus.dram.mem_array[2]);
    TEST_ASSERT_TRUE(cpu->halt);
}

// ****** SW
void it_executes_sw() {
    int32_t instruction;
    int16_t offset; // 12 bit
    uint8_t rs1 = 2, rs2 = 3, funx = 2, opcode = 0x23;

    cpu->bus.dram.mem_array[0] = 0x51;
    cpu->bus.dram.mem_array[1] = 0x6d;
    cpu->bus.dram.mem_array[2] = 0x01;
    cpu->bus.dram.mem_array[3] = 0x33;
    cpu->bus.dram.mem_array[4] = 0x10;

    cpu->regs[rs1] = DRAM_BASE;
    cpu->regs[rs2] = 0xabcdef98;
    offset = 0;
    instruction =
        ((offset >> 5) << 25) + (rs2 << 20) + (rs1 << 15) +
        (funx << 12) + ((offset & 0x1f) << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT8(0x98, cpu->bus.dram.mem_array[0]);
    TEST_ASSERT_EQUAL_INT8(0xef, cpu->bus.dram.mem_array[1]);
    TEST_ASSERT_EQUAL_INT8(0xcd, cpu->bus.dram.mem_array[2]);
    TEST_ASSERT_EQUAL_INT8(0xab, cpu->bus.dram.mem_array[3]);
    TEST_ASSERT_EQUAL_INT8(0x10, cpu->bus.dram.mem_array[4]);

    cpu->regs[rs1] = DRAM_BASE + 101;
    cpu->regs[rs2] = 0x44552211;
    offset = -97;
    instruction =
        ((offset >> 5) << 25) + (rs2 << 20) + (rs1 << 15) +
        (funx << 12) + ((offset & 0x1f) << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT8(0x11, cpu->bus.dram.mem_array[4]);
    TEST_ASSERT_EQUAL_INT8(0x22, cpu->bus.dram.mem_array[5]);
    TEST_ASSERT_EQUAL_INT8(0x55, cpu->bus.dram.mem_array[6]);
    TEST_ASSERT_EQUAL_INT8(0x44, cpu->bus.dram.mem_array[7]);
}

void it_does_not_execute_sw_because_misaligned() {
    int32_t instruction;
    int16_t offset; // 12 bit
    uint8_t rs1 = 2, rs2 = 3, funx = 2, opcode = 0x23;

    cpu->bus.dram.mem_array[0] = 0x51;
    cpu->bus.dram.mem_array[1] = 0x6d;
    cpu->bus.dram.mem_array[2] = 0x01;
    cpu->bus.dram.mem_array[3] = 0x33;
    cpu->bus.dram.mem_array[4] = 0x10;

    cpu->regs[rs1] = DRAM_BASE;
    cpu->regs[rs2] = 0xabcdef98;
    offset = 3;
    instruction =
        ((offset >> 5) << 25) + (rs2 << 20) + (rs1 << 15) +
        (funx << 12) + ((offset & 0x1f) << 7) + opcode;
    decode(cpu, instruction);

    TEST_ASSERT_EQUAL_INT8(0x51, cpu->bus.dram.mem_array[0]);
    TEST_ASSERT_EQUAL_INT8(0x6d, cpu->bus.dram.mem_array[1]);
    TEST_ASSERT_EQUAL_INT8(0x01, cpu->bus.dram.mem_array[2]);
    TEST_ASSERT_EQUAL_INT8(0x33, cpu->bus.dram.mem_array[3]);
    TEST_ASSERT_EQUAL_INT8(0x10, cpu->bus.dram.mem_array[4]);
    TEST_ASSERT_TRUE(cpu->halt);
}

// ****** JAL

// Pack a JAL instruction using the standard RISC-V J-type immediate layout.
// imm is a byte offset (even, range +/- 1 MiB).
static uint32_t pack_jal(int32_t imm, uint8_t rd) {
    uint32_t u = (uint32_t)imm;
    return (((u >> 20) & 0x1)   << 31) | // imm[20]
           (((u >> 1)  & 0x3FF) << 21) | // imm[10:1]
           (((u >> 11) & 0x1)   << 20) | // imm[11]
           (((u >> 12) & 0xFF)  << 12) | // imm[19:12]
           ((uint32_t)rd << 7) | 0x6F;
}

void it_executes_jal() {
    uint8_t rd = 1;

    // decode() runs after step() would have advanced the PC, so cpu->pc points
    // to the instruction *after* the jal (jal address + 4).

    // Forward jump of +124 bytes (e.g. jal to a nearby subroutine)
    cpu->pc = 0x80000004;
    cpu->regs[rd] = 0x12345678;
    decode(cpu, pack_jal(124, rd));
    TEST_ASSERT_EQUAL_HEX32(0x80000004, cpu->regs[rd]);     // link = return address
    TEST_ASSERT_EQUAL_HEX32(0x80000000 + 124, cpu->pc);    // target = jal_addr + imm

    // Backward jump of -256 bytes (e.g. a loop back edge)
    cpu->pc = 0x80000104;
    cpu->regs[rd] = 0x12345678;
    decode(cpu, pack_jal(-256, rd));
    TEST_ASSERT_EQUAL_HEX32(0x80000104, cpu->regs[rd]);
    TEST_ASSERT_EQUAL_HEX32(0x80000100 - 256, cpu->pc);
}


// ***************** execute_r_type tests ********************** //

// Utility function to pack an R-Type instruction
uint32_t pack_r_type(uint8_t funct7, uint8_t rs2, uint8_t rs1, uint8_t funct3, uint8_t rd) {
    uint32_t opcode = 0x33;
    return ((uint32_t)funct7 << 25) | ((uint32_t)rs2 << 20) | ((uint32_t)rs1 << 15) |
           ((uint32_t)funct3 << 12) | ((uint32_t)rd << 7) | opcode;
}

// ****** ADD and SUB
void it_executes_r_type_add_and_sub_with_edge_cases(void) {
    uint8_t rd = 1, rs1 = 2, rs2 = 3;
    uint32_t instr;

    cpu->regs[rs1] = 15;
    cpu->regs[rs2] = 27;
    instr = pack_r_type(0x00, rs2, rs1, 0x0, rd);
    decode(cpu, instr);

    TEST_ASSERT_EQUAL_INT32(42, cpu->regs[rd]);

    cpu->regs[rs1] = 0x7FFFFFFF;
    cpu->regs[rs2] = 1;
    decode(cpu, instr);

    TEST_ASSERT_EQUAL_INT32((int32_t)0x80000000, cpu->regs[rd]);

    cpu->regs[rs1] = 50;
    cpu->regs[rs2] = 20;
    instr = pack_r_type(0x20, rs2, rs1, 0x0, rd);
    decode(cpu, instr);

    TEST_ASSERT_EQUAL_INT32(30, cpu->regs[rd]);

    cpu->regs[rs1] = 10;
    cpu->regs[rs2] = 20;
    decode(cpu, instr);

    TEST_ASSERT_EQUAL_INT32(-10, cpu->regs[rd]);
}

// ****** SLL, SRL, SRA
void it_executes_r_type_shifts_sll_srl_sra(void) {
    uint8_t rd = 1, rs1 = 2, rs2 = 3;
    uint32_t instr;

    cpu->regs[rs1] = 0x1;
    cpu->regs[rs2] = 4;
    instr = pack_r_type(0x00, rs2, rs1, 0x1, rd);
    decode(cpu, instr);

    TEST_ASSERT_EQUAL_INT32(0x10, cpu->regs[rd]);

    cpu->regs[rs1] = 0x1;
    cpu->regs[rs2] = 36;
    decode(cpu, instr);

    TEST_ASSERT_EQUAL_INT32(0x10, cpu->regs[rd]);

    cpu->regs[rs1] = 0x80000000;
    cpu->regs[rs2] = 1;
    instr = pack_r_type(0x00, rs2, rs1, 0x5, rd);
    decode(cpu, instr);

    TEST_ASSERT_EQUAL_INT32(0x40000000, cpu->regs[rd]);

    cpu->regs[rs1] = 0x80000000;
    cpu->regs[rs2] = 1;
    instr = pack_r_type(0x20, rs2, rs1, 0x5, rd);
    decode(cpu, instr);

    TEST_ASSERT_EQUAL_INT32(0xC0000000, cpu->regs[rd]);
}

// ****** SLT and SLTU
void it_executes_r_type_slt_and_sltu(void) {
    uint8_t rd = 1, rs1 = 2, rs2 = 3;
    uint32_t instr;

    cpu->regs[rs1] = -1;
    cpu->regs[rs2] = 1;
    instr = pack_r_type(0x00, rs2, rs1, 0x2, rd);
    decode(cpu, instr);

    TEST_ASSERT_EQUAL_INT32(1, cpu->regs[rd]);

    cpu->regs[rs1] = -1;
    cpu->regs[rs2] = 1;
    instr = pack_r_type(0x00, rs2, rs1, 0x3, rd);
    decode(cpu, instr);

    TEST_ASSERT_EQUAL_INT32(0, cpu->regs[rd]);
}

// ****** XOR, OR, AND
void it_executes_r_type_logical_ops_xor_or_and(void) {
    uint8_t rd = 1, rs1 = 2, rs2 = 3;
    uint32_t instr;

    cpu->regs[rs1] = 0x12345678;
    cpu->regs[rs2] = 0x9ABCDEF0;

    instr = pack_r_type(0x00, rs2, rs1, 0x4, rd);
    decode(cpu, instr);

    TEST_ASSERT_EQUAL_INT32(0x12345678 ^ 0x9ABCDEF0, cpu->regs[rd]);

    instr = pack_r_type(0x00, rs2, rs1, 0x6, rd);
    decode(cpu, instr);

    TEST_ASSERT_EQUAL_INT32(0x12345678 | 0x9ABCDEF0, cpu->regs[rd]);

    instr = pack_r_type(0x00, rs2, rs1, 0x7, rd);
    decode(cpu, instr);

    TEST_ASSERT_EQUAL_INT32(0x12345678 & 0x9ABCDEF0, cpu->regs[rd]);
}

// ****** R-TYPE HARDWIRED SAFETY
void it_executes_r_type_and_should_not_overwrite_x0(void) {
    uint8_t rd = 0, rs1 = 2, rs2 = 3;
    uint32_t instr;

    cpu->regs[rs1] = 50;
    cpu->regs[rs2] = 50;

    instr = pack_r_type(0x00, rs2, rs1, 0x0, rd);
    decode(cpu, instr);

    TEST_ASSERT_EQUAL_INT32(0, cpu->regs[0]);
}


// ***************** execute_branch tests ********************** //

// Utility function to pack a B-Type instruction (Must be defined first)
uint32_t pack_b_type(uint8_t imm12, uint8_t imm11, uint8_t rs2, uint8_t rs1, uint8_t funct3, uint8_t imm4_1, uint8_t imm11_5) {
    uint32_t opcode = 0x63;
    return ((uint32_t)imm12 << 31) | ((uint32_t)imm11_5 << 25) | ((uint32_t)rs2 << 20) |
           ((uint32_t)rs1 << 15) | ((uint32_t)funct3 << 12) | ((uint32_t)imm4_1 << 8) |
           ((uint32_t)imm11 << 7) | opcode;
}

// ****** BEQ and BNE
void it_executes_b_type_beq_and_bne(void) {
    uint8_t rs1 = 2, rs2 = 3;
    uint32_t instr;

    // BEQ: Equal (Take branch: offset +8)
    cpu->pc = 0x80000000 + 4; // Add 4 here to simulate the advanced state
    cpu->regs[rs1] = 42;
    cpu->regs[rs2] = 42;
    instr = pack_b_type(0, 0, rs2, rs1, 0x0, 4, 0); // Offset 8
    decode(cpu, instr);
    TEST_ASSERT_EQUAL_UINT32(0x80000000 + 8, cpu->pc);

    // BEQ: Not Equal (Skip branch: moves to next instruction +4)
    cpu->pc = 0x80000000 + 4;
    cpu->regs[rs2] = 99;
    decode(cpu, instr);
    TEST_ASSERT_EQUAL_UINT32(0x80000000 + 4, cpu->pc);

    // BNE: Not Equal (Take branch: offset +12)
    cpu->pc = 0x80000000 + 4;
    instr = pack_b_type(0, 0, rs2, rs1, 0x1, 6, 0); // Offset 12
    decode(cpu, instr);
    TEST_ASSERT_EQUAL_UINT32(0x80000000 + 12, cpu->pc);
}

// ****** BLT and BGE (Signed)
void it_executes_b_type_blt_and_bge_signed(void) {
    uint8_t rs1 = 2, rs2 = 3;
    uint32_t instr;

    // BLT: Signed Less Than (-5 < 2 -> Take branch: offset +16)
    cpu->pc = 0x80000000 + 4;
    cpu->regs[rs1] = -5;
    cpu->regs[rs2] = 2;
    instr = pack_b_type(0, 0, rs2, rs1, 0x4, 8, 0); // Offset 16
    decode(cpu, instr);
    TEST_ASSERT_EQUAL_UINT32(0x80000000 + 16, cpu->pc);

    // BGE: Signed Greater Than or Equal (-5 >= 2 -> Skip branch: +4)
    cpu->pc = 0x80000000 + 4;
    instr = pack_b_type(0, 0, rs2, rs1, 0x5, 8, 0);
    decode(cpu, instr);
    TEST_ASSERT_EQUAL_UINT32(0x80000000 + 4, cpu->pc);
}

// ****** BLTU and BGEU (Unsigned)
void it_executes_b_type_bltu_and_bgeu_unsigned(void) {
    uint8_t rs1 = 2, rs2 = 3;
    uint32_t instr;

    // BLTU: Unsigned Less Than (2 < -5 unsigned -> Take branch: offset +20)
    cpu->pc = 0x80000000 + 4;
    cpu->regs[rs1] = 2;
    cpu->regs[rs2] = -5;
    instr = pack_b_type(0, 0, rs2, rs1, 0x6, 10, 0); // Offset 20
    decode(cpu, instr);
    TEST_ASSERT_EQUAL_UINT32(0x80000000 + 20, cpu->pc);
}

// ***************** execute_system testing ********************** //

void it_executes_system_ecall_and_ebreak(void) {
    // Test ECALL (0x00000073)
    cpu->pc = 0x80000000 + 4; // Simulate advanced PC
    cpu->halt = false;
    uint32_t ecall_instr = 0x00000073;

    decode(cpu, ecall_instr);
    TEST_ASSERT_TRUE(cpu->halt);

    // Test EBREAK (0x00100073)
    cpu->pc = 0x80000000 + 4;
    cpu->halt = false;
    uint32_t ebreak_instr = 0x00100073;

    decode(cpu, ebreak_instr);
    TEST_ASSERT_TRUE(cpu->halt);
}

// ***************** execute_fence testing ********************** //

void it_executes_fence_instructions(void) {
    // Example instruction: 0x0FF0000F (FENCE rw, rw)
    cpu->pc = 0x80000000 + 4;
    cpu->halt = false;
    uint32_t fence_instr = 0x0FF0000F;

    decode(cpu, fence_instr);
    TEST_ASSERT_FALSE(cpu->halt);

    // Example instruction: 0x0000100F (FENCE.I)
    cpu->pc = 0x80000000 + 4;
    cpu->halt = false;
    uint32_t fence_i_instr = 0x0000100F;

    decode(cpu, fence_i_instr);
    TEST_ASSERT_FALSE(cpu->halt);
}


// ***************** Extra Edge Case Testing ********************** //

void it_executes_jalr_and_forces_alignment(void) {
    uint8_t rd = 1, rs1 = 2;
    uint32_t jalr_instr = (3 << 20) | (rs1 << 15) | (0 << 12) | (rd << 7) | 0x67;

    cpu->pc = 0x80000100;
    cpu->regs[rs1] = 0x80000001;
    cpu->halt = false;

    decode(cpu, jalr_instr);

    TEST_ASSERT_EQUAL_UINT32(0x80000004, cpu->pc);
    // Equal to 0x80000100 instead of 104 because PC is not pre-advanced by the fetch loop here
    TEST_ASSERT_EQUAL_UINT32(0x80000100, cpu->regs[rd]);
    TEST_ASSERT_FALSE(cpu->halt);
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(it_should_create_cpu);
    RUN_TEST(it_should_read_basic_file);

    RUN_TEST(it_executes_lui_and_should_not_overwrite_x0);
    RUN_TEST(it_executes_lui_and_should_write_to_x1);
    RUN_TEST(it_executes_lui_and_should_write_to_all_regs);
    RUN_TEST(it_executes_lui_and_should_handle_negative_imm);

    RUN_TEST(it_executes_auipc_and_should_not_write_to_xX_or_add_to_pc);
    RUN_TEST(it_executes_auipc_and_should_write_to_x1);
    RUN_TEST(it_executes_auipc_and_should_write_to_all_regs);

    RUN_TEST(it_executes_addi_with_positive_numbers);
    RUN_TEST(it_executes_addi_with_negative_numbers);
    RUN_TEST(it_executes_addi_and_should_handle_overflow);

    RUN_TEST(it_executes_slti);
    RUN_TEST(it_executes_sltiu);
    RUN_TEST(it_executes_xori);
    RUN_TEST(it_executes_ori);
    RUN_TEST(it_executes_andi);

    RUN_TEST(it_executes_slli);
    RUN_TEST(it_executes_slli_and_should_halt_when_6_top_bits_set);
    RUN_TEST(it_executes_slli_and_should_not_halt_when_7th_top_bit_set);

    RUN_TEST(it_executes_srli);
    RUN_TEST(it_executes_srli_and_should_halt_when_6_top_bits_set);
    RUN_TEST(it_executes_srli_and_should_not_halt_when_7th_top_bit_set);

    RUN_TEST(it_executes_srai);
    RUN_TEST(it_executes_srai_repetitively);
    RUN_TEST(it_executes_srai_and_should_halt_when_6_top_bits_set);
    RUN_TEST(it_executes_srai_and_should_not_halt_when_7th_top_bit_set);

    RUN_TEST(it_executes_lb);
    RUN_TEST(it_executes_lh);
    RUN_TEST(it_executes_lw);
    RUN_TEST(it_executes_lbu);
    RUN_TEST(it_executes_lhu);

    RUN_TEST(it_executes_sb);
    RUN_TEST(it_executes_sh);
    RUN_TEST(it_does_not_execute_sh_because_misaligned);
    RUN_TEST(it_executes_sw);
    RUN_TEST(it_does_not_execute_sw_because_misaligned);

    RUN_TEST(it_executes_jal);

    // execute_r_type tests
    RUN_TEST(it_executes_r_type_add_and_sub_with_edge_cases);
    RUN_TEST(it_executes_r_type_shifts_sll_srl_sra);
    RUN_TEST(it_executes_r_type_slt_and_sltu);
    RUN_TEST(it_executes_r_type_logical_ops_xor_or_and);
    RUN_TEST(it_executes_r_type_and_should_not_overwrite_x0);

    // execute_branch tests
    RUN_TEST(it_executes_b_type_beq_and_bne);
    RUN_TEST(it_executes_b_type_blt_and_bge_signed);
    RUN_TEST(it_executes_b_type_bltu_and_bgeu_unsigned);

    // execute_system tests
    RUN_TEST(it_executes_system_ecall_and_ebreak);

    // execute_fence tests
    RUN_TEST(it_executes_fence_instructions);

    // extra edge cases tests
    RUN_TEST(it_executes_jalr_and_forces_alignment);

    return UNITY_END();
}
