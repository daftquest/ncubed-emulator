#ifndef CPU_H
#define CPU_H

#include <stdint.h>
#include <stdbool.h>

#include "../memory/memory.h"
#include "../memory/bus.h"

#define STATUS_EXL       (1ULL << 1)
#define CAUSE_BD         (1ULL << 31)
#define CAUSE_EXCCODE    (0x1FULL << 2)
#define EXCEPTION_VECTOR 0x80000180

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

enum COP0Register {
    COP0_INDEX     = 0,
    COP0_RANDOM    = 1,
    COP0_ENTRYLO0  = 2,
    COP0_ENTRYLO1  = 3,
    COP0_CONTEXT   = 4,
    COP0_PAGEMASK  = 5,
    COP0_WIRED     = 6,
    COP0_BADVADDR  = 8,
    COP0_COUNT     = 9,
    COP0_ENTRYHI   = 10,
    COP0_COMPARE   = 11,
    COP0_STATUS    = 12,
    COP0_CAUSE     = 13,
    COP0_EPC       = 14,
    COP0_PRID      = 15,
    COP0_CONFIG    = 16,
    COP0_WATCHLO   = 18,
    COP0_WATCHHI   = 19,
    COP0_XCONTEXT  = 20,
    COP0_ECC       = 26,
    COP0_CACHEERR  = 27,
    COP0_TAGLO     = 28,
    COP0_TAGHI     = 29,
    COP0_ERROREPC  = 30
};

enum ExceptionCode {
    EXCEPTION_INTERRUPT          = 0,
    EXCEPTION_TLB_MODIFICATION    = 1,
    EXCEPTION_TLB_LOAD            = 2,
    EXCEPTION_TLB_STORE           = 3,
    EXCEPTION_ADDRESS_LOAD        = 4,
    EXCEPTION_ADDRESS_STORE       = 5,
    EXCEPTION_BUS_INSTRUCTION     = 6,
    EXCEPTION_BUS_DATA            = 7,
    EXCEPTION_SYSCALL              = 8,
    EXCEPTION_BREAKPOINT          = 9,
    EXCEPTION_RESERVED_INSTRUCTION = 10,
    EXCEPTION_COPROCESSOR_UNUSABLE = 11,
    EXCEPTION_OVERFLOW            = 12,
    EXCEPTION_TRAP                = 13
};

struct CPU {
    uint64_t registers[32];
    uint64_t pc;
    uint64_t current_instruction_address;

    bool exception_occurred;
    
    bool branch_pending;
    uint64_t branch_target;
    bool branch_likely_pending;

    uint64_t hi;
    uint64_t lo;

    uint64_t cop0_registers[32];

    uint64_t branch_instruction_address;
    bool instruction_in_delay_slot;
};

void cpu_init(struct CPU *cpu);

uint32_t cpu_fetch_instruction(struct CPU *cpu, struct Bus *bus);

struct DecodedInstruction cpu_decode_instruction(uint32_t instruction);

void cpu_execute_instruction(struct CPU *cpu, struct Bus *bus, struct DecodedInstruction instruction);

void cpu_raise_exception(struct CPU *cpu, enum ExceptionCode code);

#endif