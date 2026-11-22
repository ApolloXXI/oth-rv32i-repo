#include "../include/cpu.h"
#include <stdint.h>
#include <stdio.h>

// Initialize registers and set the Program Counter to the entry point
void cpu_init(CPU *cpu) {
    cpu->pc = DRAM_BASE; // RISC-V programs traditionally start at 0x80000000
    cpu->halt = false;

    // Clear all 32 registers
    for (int i = 0; i < 32; i++) {
        cpu->regs[i] = 0;
    }
}

// One Fetch -> Decode -> Execute cycle. Shared by the frame loop and the
// interactive step debugger so both drive the CPU identically.
void step(CPU *cpu) {
    // 1. FETCH: Use the Bus to read a 32-bit (4 byte) instruction from memory
    uint32_t instruction = bus_read(&cpu->bus, cpu->pc, 32);

    // Move the PC forward to the next instruction in sequence
    cpu->pc += 4;

    // 2. DECODE & EXECUTE: Parse and run the instruction
    decode(cpu, instruction);

    // Hardwired safety: Register x0 must always stay exactly 0 in RISC-V
    cpu->regs[0] = 0;
}

// The main loop from UML diagram
// Runs the Fetch -> Decode -> Execute cycle for at most one frame's worth
// of instructions, so the caller's event loop keeps servicing the OS window
void run(CPU *cpu) {
    for (uint32_t i = 0; i < INSTRUCTIONS_PER_FRAME && !cpu->halt; i++) {
        step(cpu);
    }
}

// Prints the program counter and all 32 registers (with ABI names) so the
// internal CPU state is visible during debugging / step mode.
void cpu_dump_state(CPU *cpu) {
    static const char *abi[32] = {
        "zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2",
        "s0",  "s1", "a0", "a1", "a2", "a3", "a4", "a5",
        "a6",  "a7", "s2", "s3", "s4", "s5", "s6", "s7",
        "s8",  "s9", "s10","s11","t3", "t4", "t5", "t6"
    };

    printf("\n========================= CPU STATE =========================\n");
    printf("PC = 0x%08X\n", cpu->pc);
    for (int i = 0; i < 32; i++) {
        printf("x%-2d %-4s = 0x%08X   ", i, abi[i], cpu->regs[i]);
        if (i % 4 == 3) printf("\n");
    }
    printf("=============================================================\n");
}

// Breaks down the instruction type
void decode(CPU *cpu, uint32_t instruction) {
    // We isolate the lowest 7 bits to find out what operation this is
    uint32_t opcode = instruction & 0x7F;

    switch (opcode) {
        case 0x37: execute_lui(cpu, instruction); break; // U
        case 0x17: execute_auipc(cpu, instruction); break; // U
        case 0x13: execute_addi(cpu, instruction); break; // I
        case 0x03: // Load instructions (e.g., lw, lh, lb)
            execute_load(cpu, instruction);
            break;
        case 0x23: // Store instructions (e.g., sw, sh, sb)
            execute_store(cpu, instruction);
            break;
        case 0x6F: execute_jal(cpu, instruction); break; // JAL
        case 0x67: execute_jalr(cpu, instruction); break; // JALR
        case 0x33: // Register to Register instructions
            execute_r_type(cpu, instruction);
            break;
        case 0x63: // Branch instructions
            execute_branch(cpu, instruction);
            break;
        case 0x73: // System instructions (ECALL/EBREAK)
            execute_system(cpu, instruction);
            break;
        case 0x0F: // FENCE instructions
            execute_fence(cpu, instruction);
            break;
        default:
            printf("Unknown or unhandled opcode: 0x%x\n", opcode);
            fflush(stdout);
            cpu->halt = true;
            break;
    }
}

// Handles pulling data from memory into a register
// I-type format
void execute_load(CPU *cpu, uint32_t instruction) {
    uint32_t rd = (instruction >> 7) & 0x1F;
    uint32_t funct3 = (instruction >> 12) & 0x7;
    uint32_t rs1 = (instruction >> 15) & 0x1F;

    // Extract and sign-extend the 12-bit immediate offset
    int32_t imm = (int32_t)instruction >> 20;

    // calculate the target address
    uint32_t target_addr = cpu->regs[rs1] + imm;

    // Memory alignment checks
    if (funct3 == 0x2 && (target_addr % 4 != 0)) { // LW
        printf("Exception: Misaligned load (LW) at 0x%08X\n", target_addr);
        cpu->halt = true;
        return;
    }
    if ((funct3 == 0x1 || funct3 == 0x5) && (target_addr % 2 != 0)) { // LH or LHU
        printf("Exception: Misaligned load (LH/LHU) at 0x%08X\n", target_addr);
        cpu->halt = true;
        return;
    }

    // determine size and fetch data from the bus channel
    uint32_t data;

    switch (funct3) {
        // todo@RV32I_5 ticket
        
        case 0x0: // LB (Load Byte - 8 bits)
            data = bus_read(&cpu->bus, target_addr, 8);
            cpu->regs[rd] = (int32_t)(int8_t)data;
            break;
        case 0x1: // LH (Load Halfword - 16 bits)
            data = bus_read(&cpu->bus, target_addr, 16);
            cpu->regs[rd] = (int32_t)(int16_t)data;
            break;
        case 0x2: // LW (Load Word - 32 bits)
            data = bus_read(&cpu->bus, target_addr, 32);
            cpu->regs[rd] = data;
            break;
        case 0x4: // LBU (Load Byte Unsigned - 8 bits)
            cpu->regs[rd] = bus_read(&cpu->bus, target_addr, 8);
            break;
        case 0x5: // LHU (Load Halfword Unsigned - 16 bits)
            cpu->regs[rd] = bus_read(&cpu->bus, target_addr, 16);
            break;
        default:
            printf("Unknown load funct3: 0x%x\n", funct3);
            cpu->halt = true;
            break;
    }

    // the load needs to occur for other things like traps and exceptions
    // keep the x0 = 0 afterward
    cpu->regs[0] = 0;
}

// Handles pushing data from a register out to memory
void execute_store(CPU *cpu, uint32_t instruction) {
    uint32_t funct3 = (instruction >> 12) & 0x7;
    uint32_t rs1 = (instruction >> 15) & 0x1F;
    uint32_t rs2 = (instruction >> 20) & 0x1F;

    int32_t imm = ((instruction >> 25) << 5) | ((instruction >> 7) & 0x1F);
    imm = (int32_t)(imm << 20) >> 20;

    uint32_t addr = cpu->regs[rs1] + imm;
    uint32_t value = cpu->regs[rs2];

    if (funct3 == 0x2 && (addr % 4 != 0)) {
        printf("Exception: Misaligned store (SW) at 0x%08X\n", addr);
        cpu->halt = true; return;
    }
    if (funct3 == 0x1 && (addr % 2 != 0)) {
        printf("Exception: Misaligned store (SH) at 0x%08X\n", addr);
        cpu->halt = true; return;
    }

    switch (funct3) {
        case 0x0: // SB
            bus_write(&cpu->bus, addr, 8, value);
            break;  
        case 0x1: // SH
            bus_write(&cpu->bus, addr, 16, value);
            break;
        case 0x2: // SW
            bus_write(&cpu->bus, addr, 32, value);
            break;
        default:
            printf("Unknown store funct3: 0x%x\n", funct3);
            cpu->halt = true;
    }
}

// U-type format
void execute_lui(CPU *cpu, uint32_t instruction) {
    uint32_t rd = (instruction >> 7) & 0x1F;
    uint32_t imm = instruction & 0xFFFFF000;

    if (rd != 0) cpu->regs[rd] = imm;
}

// U-type format
void execute_auipc(CPU *cpu, uint32_t instruction) {
    uint32_t rd = (instruction >> 7) & 0x1F;
    uint32_t imm = instruction & 0xFFFFF000;

    // AUIPC adds the immediate to the address of the AUIPC instruction itself.
    // step() already advanced pc by 4, so subtract it back (as jal/branch do).
    if (rd != 0) cpu->regs[rd] = imm + (cpu->pc - 4);
}

// I-type format
void execute_addi(CPU *cpu, uint32_t instruction) {
    uint32_t rd = (instruction >> 7) & 0x1F;
    uint32_t funct3 = (instruction >> 12) & 0x7;
    uint32_t rs1 = (instruction >> 15) & 0x1F;
    int32_t imm = (int32_t)instruction >> 20; // Sign-extended immediate
    uint32_t uimm = instruction >> 20; // Unsigned immediate
    uint8_t shamt = (instruction >> 20) & 0x1F;
    uint32_t top6  = instruction >> 26;

    if (rd == 0) return; // ensure never write to x0

    switch (funct3) {
        case 0x0: // ADDI (Add Immediate)
            cpu->regs[rd] = cpu->regs[rs1] + imm;
            break;

        case 0x1: // SLLI (Shift Left Logic Immediate)
            if (top6 & 0x3f) {
                printf("Unsupported top 6 bits of SLLI: 0x%x\n", top6);
                cpu->halt = true;
                break;
            }
            cpu->regs[rd] = cpu->regs[rs1] << shamt;
            break;

        case 0x2: // SLTI (Set Less Than Immediate)
            cpu->regs[rd] = ((int32_t)cpu->regs[rs1] < imm) ? 1 : 0;
            break;

        case 0x3: // SLTIU (Set Less Than Immediate Unsigned)
            cpu->regs[rd] = ((uint32_t)cpu->regs[rs1] < uimm) ? 1 : 0;
            break;

        case 0x4: // XORI (Exclusive OR Immediate)
            cpu->regs[rd] = cpu->regs[rs1] ^ imm;
            break;

        case 0x5:
            // SRAI (Shift Right Arithmetic Immediate)
            if ((top6 & 0x3f) == 0x10) {
                cpu->regs[rd] = (int32_t)cpu->regs[rs1] >> shamt;
                break;
            }
            // SRLI (Shift Right Logic Immediate)
            if (top6 & 0x3f) {
                printf("Opcode: 0x13, funct3: 0x5 - unsupported top 6 bits instruction: 0x%x\n", top6);
                cpu->halt = true;
                break;
            }
            cpu->regs[rd] = (uint32_t)cpu->regs[rs1] >> shamt;
            break;

        case 0x6: // ORI (Bitwise OR Immediate)
            cpu->regs[rd] = cpu->regs[rs1] | imm;
            break;

        case 0x7: // ANDI (Bitwise AND Immediate)
            cpu->regs[rd] = cpu->regs[rs1] & imm;
            break;

        default:
            printf("Unhandled funct3 for Opcode 0x13: 0x%x\n", funct3);
            cpu->halt = true;
            break;
    }
}

void execute_jal(CPU *cpu, uint32_t instruction) {
    uint32_t rd = (instruction >> 7) & 0x1F;

    // J-type immediate (RISC-V unprivileged ISA): the 20 offset bits are
    // scattered across the instruction word and imm[0] is always 0.
    int32_t imm = (((instruction >> 31) & 0x1)   << 20) | // imm[20]
                  (((instruction >> 21) & 0x3FF) << 1)  | // imm[10:1]
                  (((instruction >> 20) & 0x1)   << 11) | // imm[11]
                  (((instruction >> 12) & 0xFF)  << 12);  // imm[19:12]

    // Sign-extend from bit 20
    imm = (imm << 11) >> 11;

    if (rd != 0) {
        cpu->regs[rd] = cpu->pc;
    }

    // -4 because it's added before decoding
    cpu->pc = (cpu->pc - 4) + imm;
}


// JALR (jump and link register)
void execute_jalr(CPU *cpu, uint32_t instruction) {
    uint32_t rd     = (instruction >> 7) & 0x1F;
    uint32_t funct3 = (instruction >> 12) & 0x7;
    uint32_t rs1    = (instruction >> 15) & 0x1F;
    int32_t imm     = (int32_t)instruction >> 20; // Sign-extended 12-bit immediate

    if (funct3 != 0x0) {
        printf("Unhandled JALR funct3: 0x%x\n", funct3);
        cpu->halt = true;
        return;
    }

    // Save the return address (the next sequential instruction) into rd if rd != x0
    uint32_t return_addr = cpu->pc;

    // Calculate target address and clear the lowest bit (forced alignment)
    uint32_t target_addr = (cpu->regs[rs1] + imm) & ~1U;

    if (rd != 0) {
        cpu->regs[rd] = return_addr;
    }

    cpu->pc = target_addr;
}


// Register to Register Operations
void execute_r_type(CPU *cpu, uint32_t instruction) {
    uint32_t rd     = (instruction >> 7) & 0x1F;
    uint32_t funct3 = (instruction >> 12) & 0x7;
    uint32_t rs1    = (instruction >> 15) & 0x1F;
    uint32_t rs2    = (instruction >> 20) & 0x1F;
    uint32_t funct7 = (instruction >> 25) & 0x7F;

    if (rd == 0) return; // Hardwired safety for x0

    uint32_t val1 = cpu->regs[rs1];
    uint32_t val2 = cpu->regs[rs2];
    uint8_t shamt = val2 & 0x1F; // Shift amount comes from the lower 5 bits of rs2

    switch (funct3) {
        case 0x0:
            if (funct7 == 0x00) {      // ADD
                cpu->regs[rd] = val1 + val2;
            } else if (funct7 == 0x20) { // SUB
                cpu->regs[rd] = val1 - val2;
            }
            break;

        case 0x1: // SLL (Shift Left Logical)
            cpu->regs[rd] = val1 << shamt;
            break;

        case 0x2: // SLT (Set Less Than - Signed)
            cpu->regs[rd] = ((int32_t)val1 < (int32_t)val2) ? 1 : 0;
            break;

        case 0x3: // SLTU (Set Less Than - Unsigned)
            cpu->regs[rd] = (val1 < val2) ? 1 : 0;
            break;

        case 0x4: // XOR
            cpu->regs[rd] = val1 ^ val2;
            break;

        case 0x5:
            if (funct7 == 0x00) {      // SRL (Shift Right Logical)
                cpu->regs[rd] = val1 >> shamt;
            } else if (funct7 == 0x20) { // SRA (Shift Right Arithmetic)
                cpu->regs[rd] = (int32_t)val1 >> shamt;
            }
            break;

        case 0x6: // OR
            cpu->regs[rd] = val1 | val2;
            break;

        case 0x7: // AND
            cpu->regs[rd] = val1 & val2;
            break;

        default:
            printf("Unknown funct3 for R-type: 0x%x\n", funct3);
            cpu->halt = true;
            break;
    }
}

// Opcode 0x63: Conditional Branches
void execute_branch(CPU *cpu, uint32_t instruction) {
    uint32_t funct3 = (instruction >> 12) & 0x7;
    uint32_t rs1    = (instruction >> 15) & 0x1F;
    uint32_t rs2    = (instruction >> 20) & 0x1F;

    // Isolate bits cleanly from unsigned container
    int32_t imm = (((instruction >> 31) & 0x1)  << 12) | // imm[12]
                  (((instruction >> 7)  & 0x1)  << 11) | // imm[11]
                  (((instruction >> 25) & 0x3F) << 5)  | // imm[10:5]
                  (((instruction >> 8)  & 0xF)  << 1);  // imm[4:1]

    // Secure arithmetic sign extension from bit 12
    if (imm & (1 << 12)) {
        imm |= 0xFFFFF000;
    }

    uint32_t val1 = cpu->regs[rs1];
    uint32_t val2 = cpu->regs[rs2];
    bool take_branch = false;

    switch (funct3) {
        case 0x0: take_branch = (val1 == val2); break;                      // BEQ
        case 0x1: take_branch = (val1 != val2); break;                      // BNE
        case 0x4: take_branch = ((int32_t)val1 < (int32_t)val2); break;     // BLT
        case 0x5: take_branch = ((int32_t)val1 >= (int32_t)val2); break;    // BGE
        case 0x6: take_branch = (val1 < val2); break;                       // BLTU
        case 0x7: take_branch = (val1 >= val2); break;                      // BGEU
        default:
            printf("Unknown branch funct3: 0x%x\n", funct3);
            cpu->halt = true;
            return;
    }

    // Capture the exact location where this branch instruction lives
    uint32_t orig_pc = cpu->pc - 4;

    if (take_branch) {
        cpu->pc = orig_pc + imm;
    } else {
        cpu->pc = orig_pc + 4;
    }
}

// System Instructions (ECALL / EBREAK)
void execute_system(CPU *cpu, uint32_t instruction) {
    // Both ECALL and EBREAK encode their type into the high immediate bits
    // ECALL:  0x00000073
    // EBREAK: 0x00100073
    uint32_t imm = (instruction >> 20);

    if (imm == 0x0) { // ECALL
        printf("Environment Call (ECALL) at PC: %d.\n", cpu->pc - 4);
        cpu->regs[1] = 0x1000; // x1 is value return register by spec
        cpu->halt = true;
    } else if (imm == 0x1) { // EBREAK
        // useful for the debugger
        printf("Breakpoint Trap (EBREAK) at PC: %d.\n", cpu->pc - 4);
        cpu->regs[1] = 0x2000; // x1 is value return register by spec
        cpu->halt = true;
    } else {
        printf("Unhandled System Instruction/CSR manipulation: 0x%08X\n", instruction);
        cpu->halt = true;
    }
}

// Memory Synchronization (FENCE)
void execute_fence(CPU *cpu, uint32_t instruction) {
    uint32_t funct3 = (instruction >> 12) & 0x7;

    switch (funct3) {
        case 0x0:
            // Orders data memory/device IO accesses.
            // Acts as a NOP in a sequential single-threaded emulator.
            break;

        case 0x1:
            // Synchronizes instruction fetch stream with memory writes.
            // Acts as a NOP in a sequential single-threaded emulator.
            break;

        default:
            printf("Unknown FENCE instruction variant: funct3 0x%x\n", funct3);
            cpu->halt = true;
            break;
    }
}


