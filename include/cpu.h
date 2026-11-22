#ifndef CPU_H
#define CPU_H

#include <stdint.h>
#include <stdbool.h>
#include "bus.h"

// Upper bound of instructions executed per run() call, so control returns
// to the SDL event loop every frame (~3 MIPS at 30 FPS)
#define INSTRUCTIONS_PER_FRAME 100000

typedef struct {
    uint32_t pc;             // Program Counter: points to current instruction
    uint32_t regs[32];       // The 32 standard RISC-V registers
    bool halt;               // Flags whether the CPU should stop running
    Bus bus;                 // CPU links directly to the system Bus
} CPU;

// methods:
void cpu_init(CPU *cpu);
void run(CPU *cpu);
void step(CPU *cpu);
void cpu_dump_state(CPU *cpu);
void decode(CPU *cpu, uint32_t instruction);
void execute_load(CPU *cpu, uint32_t instruction);
void execute_store(CPU *cpu, uint32_t instruction);
void execute_lui(CPU *cpu, uint32_t instruction);
void execute_auipc(CPU *cpu, uint32_t instruction);
void execute_addi(CPU *cpu, uint32_t instruction);
void execute_jal(CPU *cpu, uint32_t instruction);
void execute_jalr(CPU *cpu, uint32_t instruction);
void execute_r_type(CPU *cpu, uint32_t instruction);
void execute_branch(CPU *cpu, uint32_t instruction);
void execute_system(CPU *cpu, uint32_t instruction);
void execute_fence(CPU *cpu, uint32_t instruction);

#endif
