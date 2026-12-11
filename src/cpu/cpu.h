#ifndef CPU_H
#define CPU_H

#include <stdint.h>
#include <stdbool.h>

#include "../memory/memory.h"
#include "../memory/bus.h"

struct Bus;

struct DecodedInstruction {
    uint8_t opcode;
    uint8_t rs;
    uint8_t rt;
    uint8_t rd;
    uint8_t shamt;
    uint8_t funct;
    uint16_t immediate;
    uint32_t target;
};

struct CPU {
    uint64_t registers[32];
    uint64_t pc;

    bool exception_occurred;
    
    bool branch_pending;
    uint64_t branch_target;
    bool branch_likely_pending;

    uint64_t hi;
    uint64_t lo;
};

void cpu_init(struct CPU *cpu);

uint32_t cpu_fetch_instruction(struct CPU *cpu, struct Bus *bus);

struct DecodedInstruction cpu_decode_instruction(uint32_t instruction);

void cpu_execute_instruction(struct CPU *cpu, struct Bus *bus, struct DecodedInstruction instruction);

#endif