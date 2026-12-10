#include <stdbool.h>
#include <stdio.h>

#include "cpu.h"

void cpu_init(struct CPU *cpu) {
    
    for (int i = 0; i < 32; i++) {
        cpu->registers[i] = 0;
    }
    cpu->pc = 0;
    cpu->exception_occurred = false;
}

uint32_t cpu_fetch_instruction(struct CPU *cpu, struct Bus *bus) {
    
    if (cpu == NULL || bus == NULL) {
        return 0;
    }

    uint32_t inst = bus_read32(bus, (uint32_t)cpu->pc);
    cpu->pc += 4;
    
    return inst;
}

struct DecodedInstruction cpu_decode_instruction(uint32_t instruction) {

    struct DecodedInstruction decoded;

    decoded.opcode = (instruction >> 26) & 0x3F;
    decoded.rs = (instruction >> 21) & 0x1F;
    decoded.rt = (instruction >> 16) & 0x1F;
    decoded.rd = (instruction >> 11) & 0x1F;
    decoded.shamt = (instruction >> 6) & 0x1F;
    decoded.funct = instruction & 0x3F;
    decoded.immediate = instruction & 0xFFFF;
    decoded.target = instruction & 0x03FFFFFF;

    return decoded;
}

static bool add_overflow_32(uint32_t a, uint32_t b, uint32_t result) {
    bool a_negative = (a & 0x80000000) != 0;
    bool b_negative = (b & 0x80000000) != 0;
    bool result_negative = (result & 0x80000000) != 0;

    return (!a_negative && !b_negative && result_negative) || (a_negative && b_negative && !result_negative);
}

static bool sub_overflow_32(uint32_t a, uint32_t b, uint32_t result) {
    bool a_negative = (a & 0x80000000) != 0;
    bool b_negative = (b & 0x80000000) != 0;
    bool result_negative = (result & 0x80000000) != 0;

    return (!a_negative && b_negative && result_negative) || (a_negative && !b_negative && !result_negative);
}

void cpu_execute_instruction(struct CPU *cpu, struct DecodedInstruction instruction) {

    if (cpu == NULL) {
        return;
    }

    switch(instruction.opcode) {

        case 0: {
            // R-Type instructions

            switch (instruction.funct) {
                case 0: {
                    // SLL implementation
                    uint32_t value = cpu->registers[instruction.rt];
                    uint32_t result = value << instruction.shamt;

                    cpu->registers[instruction.rd] = (int64_t)(int32_t)result;

                    break;
                }

                case 2: {
                    // SRL implementation
                    uint32_t value = cpu->registers[instruction.rt];
                    uint32_t result = value >> instruction.shamt;

                    cpu->registers[instruction.rd] = (int64_t)(int32_t)result;

                    break;
                }

                case 32: {
                    // ADD implementation
                    uint32_t a = cpu->registers[instruction.rs];
                    uint32_t b = cpu->registers[instruction.rt];
                    uint32_t result = a + b;

                    cpu->exception_occurred = add_overflow_32(a, b, result);

                    if (!cpu->exception_occurred) {
                        cpu->registers[instruction.rd] = (int64_t)(int32_t)result;
                    }

                    break;
                }

                case 33: {
                    // ADDU implementation
                    uint32_t a = (uint32_t)cpu->registers[instruction.rs];
                    uint32_t b = (uint32_t)cpu->registers[instruction.rt];
                    uint32_t result = a + b;

                    cpu->registers[instruction.rd] = (int64_t)(int32_t)result;

                    break;
                }

                case 34: {
                    // SUB implementation
                    uint32_t a = (uint32_t)cpu->registers[instruction.rs];
                    uint32_t b = (uint32_t)cpu->registers[instruction.rt];
                    uint32_t result = a - b;

                    cpu->exception_occurred = sub_overflow_32(a, b, result);

                    if (!cpu->exception_occurred) {
                        cpu->registers[instruction.rd] = (int64_t)(int32_t)result;
                    }
                    break;
                }

                case 35: {
                    // SUBU implementation
                    uint32_t a = (uint32_t)cpu->registers[instruction.rs];
                    uint32_t b = (uint32_t)cpu->registers[instruction.rt];
                    uint32_t result = a - b;

                    cpu->registers[instruction.rd] = (int64_t)(int32_t)result;

                    break;
                }

                case 36: {
                    // AND implementation
                    uint64_t a = cpu->registers[instruction.rs];
                    uint64_t b = cpu->registers[instruction.rt];
                    uint64_t result = a & b;

                    cpu->registers[instruction.rd] = result;
                    break;
                }

                case 37: {
                    // OR implementation
                    uint64_t a = cpu->registers[instruction.rs];
                    uint64_t b = cpu->registers[instruction.rt];
                    uint64_t result = a | b;

                    cpu->registers[instruction.rd] = result;
                    break;
                }

                case 38: {
                    // XOR implementation
                    uint64_t a = cpu->registers[instruction.rs];
                    uint64_t b = cpu->registers[instruction.rt];
                    uint64_t result = a ^ b;

                    cpu->registers[instruction.rd] = result;
                    break;
                }

                case 39: {
                    // NOR implementation
                    uint64_t a = cpu->registers[instruction.rs];
                    uint64_t b = cpu->registers[instruction.rt];
                    uint64_t result = ~(a | b);

                    cpu->registers[instruction.rd] = result;
                    break;
                }

                case 42: {
                    // SLT
                    if ((int64_t)cpu->registers[instruction.rs] < (int64_t)cpu->registers[instruction.rt]) {
                        cpu->registers[instruction.rd] = 1;
                    } else {
                        cpu->registers[instruction.rd] = 0;
                    }

                    break;
                }

                case 43: {
                    // SLTU
                    if (cpu->registers[instruction.rs] < cpu->registers[instruction.rt]) {
                        cpu->registers[instruction.rd] = 1;
                    } else {
                        cpu->registers[instruction.rd] = 0;
                    }

                    break;
                }

                default: {
                    break;
                }
            }

            break;
        }

        case 8: {
            // ADDI
            int16_t immediate = (int16_t)instruction.immediate;

            uint32_t a = (uint32_t)cpu->registers[instruction.rs];
            uint32_t b = (uint32_t)(int32_t)immediate;
            uint32_t result = a + b;

            cpu->exception_occurred = add_overflow_32(a, b, result);

            if (!cpu->exception_occurred) {
                cpu->registers[instruction.rt] = (int64_t)(int32_t)result;
            }

            break;
        }

        case 9: {
            // ADDIU
            int16_t immediate = (int16_t)instruction.immediate;

            uint32_t a = (uint32_t)cpu->registers[instruction.rs];
            uint32_t b = (uint32_t)(int32_t)immediate;
            uint32_t result = a + b;

            cpu->registers[instruction.rt] = (int64_t)(int32_t)result;

            break;
        }

        case 12: {
            // ANDI
            uint64_t immediate = (uint64_t)instruction.immediate;

            uint64_t a = cpu->registers[instruction.rs];
            uint64_t result = a & immediate;

            cpu->registers[instruction.rt] = result;

            break;
        }

        case 13: {
            // ORI
            uint64_t immediate = (uint64_t)instruction.immediate;

            uint64_t a = cpu->registers[instruction.rs];
            uint64_t result = a | immediate;

            cpu->registers[instruction.rt] = result;

            break;
        }

        case 14: {
            // XORI
            uint64_t immediate = (uint64_t)instruction.immediate;

            uint64_t a = cpu->registers[instruction.rs];
            uint64_t result = a ^ immediate;

            cpu->registers[instruction.rt] = result;

            break;
        }

        case 15: {
            // LUI
            uint32_t result = (uint32_t)instruction.immediate << 16;

            cpu->registers[instruction.rt] = (int64_t)(int32_t)result;

            break;
        }
        
        default: {
            // Unsupported
            break;
        }
    }

    cpu->registers[0] = 0;

}