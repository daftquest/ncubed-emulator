#include <stdbool.h>
#include <stdio.h>

#include "cpu.h"
#include "../memory/bus.h"

void cpu_init(struct CPU *cpu) {
    
    for (int i = 0; i < 32; i++) {
        cpu->registers[i] = 0;
    }

    cpu->pc = 0;
    cpu->current_instruction_address = 0;
    cpu->exception_occurred = false;
    cpu->branch_pending = false;
    cpu->branch_target = 0;
    cpu->branch_likely_pending = false;
    cpu->hi = 0;
    cpu->lo = 0;

    cpu->branch_instruction_address = 0;
    cpu->instruction_in_delay_slot = false;

    for (int i = 0; i < 32; i++) {
        cpu->cop0_registers[i] = 0;
    }
}

uint32_t cpu_fetch_instruction(struct CPU *cpu, struct Bus *bus) {
    
    if (cpu == NULL || bus == NULL) {
        return 0;
    }

    cpu->current_instruction_address = cpu->pc;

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

void cpu_raise_exception(struct CPU *cpu, enum ExceptionCode code) {
    if (cpu == NULL) {
        return;
    }

    if ((cpu->cop0_registers[COP0_STATUS] & STATUS_EXL) == 0) {

        if (cpu->instruction_in_delay_slot) {
            cpu->cop0_registers[COP0_EPC] = cpu->branch_instruction_address;
            cpu->cop0_registers[COP0_CAUSE] |= CAUSE_BD;
        } else {
            cpu->cop0_registers[COP0_EPC] = cpu->current_instruction_address;
            cpu->cop0_registers[COP0_CAUSE] &= ~CAUSE_BD;
        }
    }

    cpu->cop0_registers[COP0_CAUSE] &= ~CAUSE_EXCCODE;
    cpu->cop0_registers[COP0_CAUSE] |= ((uint64_t)code << 2);
    cpu->cop0_registers[COP0_STATUS] |= STATUS_EXL;
    
    cpu->branch_pending = false;
    cpu->branch_likely_pending = false;
    cpu->instruction_in_delay_slot = false;

    cpu->pc = EXCEPTION_VECTOR;
    cpu->exception_occurred = true;
}

void cpu_execute_instruction(struct CPU *cpu, struct Bus *bus, struct DecodedInstruction instruction) {

    cpu->exception_occurred = false;

    if (cpu == NULL) {
        return;
    }

    bool was_branch_pending = cpu->branch_pending;
    uint64_t pending_target = cpu->branch_target;

    cpu->instruction_in_delay_slot = was_branch_pending;
    cpu->branch_instruction_address = cpu->current_instruction_address - 4;

    if (was_branch_pending) {
        cpu->branch_pending = false;
    }

    bool was_branch_likely_pending = cpu->branch_likely_pending;

    if (was_branch_likely_pending) {
        cpu->branch_likely_pending = false;
    }

    if (was_branch_likely_pending && !was_branch_pending) {
        cpu->pc += 4;
        cpu->registers[0] = 0;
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

                case 3: {
                    // SRA implementation
                    uint32_t value = cpu->registers[instruction.rt];
                    bool is_negative = (value & 0x80000000) != 0;

                    uint32_t result;

                    if (is_negative && instruction.shamt != 0) {
                        result = (value >> instruction.shamt) | ~((1U << (32 - instruction.shamt)) - 1);
                    } else {
                        result = value >> instruction.shamt;
                    }

                    cpu->registers[instruction.rd] = (int64_t)(int32_t)result;

                    break;
                }

                case 4: {
                    // SLLV implementation
                    uint32_t value = cpu->registers[instruction.rt];
                    uint32_t result = value << (cpu->registers[instruction.rs] & 0x1F);

                    cpu->registers[instruction.rd] = (int64_t)(int32_t)result;

                    break;
                }

                case 6: {
                    // SRLV implementation
                    uint32_t value = cpu->registers[instruction.rt];
                    uint32_t result = value >> (cpu->registers[instruction.rs] & 0x1F);

                    cpu->registers[instruction.rd] = (int64_t)(int32_t)result;

                    break;
                }

                case 7: {
                    // SRAV implementation
                    uint32_t value = cpu->registers[instruction.rt];
                    bool is_negative = (value & 0x80000000) != 0;
                    uint32_t shift = cpu->registers[instruction.rs] & 0x1F;

                    uint32_t result;

                    if (is_negative && shift != 0) {
                        result = (value >> shift) | ~((1U << (32 - shift)) - 1);
                    } else {
                        result = value >> shift;
                    }

                    cpu->registers[instruction.rd] = (int64_t)(int32_t)result;

                    break;
                }

                case 8: {
                    // JR implementation
                    cpu->branch_target = cpu->registers[instruction.rs];
                    cpu->branch_pending = true;

                    break;
                }

                case 9: {
                    // JALR implementation
                    cpu->registers[instruction.rd] = cpu->pc + 4;

                    cpu->branch_target = cpu->registers[instruction.rs];
                    cpu->branch_pending = true;

                    break;
                }

                case 12: {
                    // SYSCALL
                    cpu_raise_exception(cpu, EXCEPTION_SYSCALL);

                    break;
                }

                case 13: {
                    // BREAK
                    cpu_raise_exception(cpu, EXCEPTION_BREAKPOINT);

                    break;
                }

                case 16: {
                    // MFHI (Move from HI)
                    cpu->registers[instruction.rd] = cpu->hi;
                    break;
                }

                case 17: {
                    // MTHI (Move to HI)
                    cpu->hi = cpu->registers[instruction.rs];
                    break;
                }

                case 18: {
                    // MFLO (Move from LO)
                    cpu->registers[instruction.rd] = cpu->lo;
                    break;
                }

                case 19: {
                    // MTLO (Move to LO)
                    cpu->lo = cpu->registers[instruction.rs];
                    break;
                }

                case 24: {
                    // MULT (Signed Multiply)

                    int32_t a = (int32_t)cpu->registers[instruction.rs];
                    int32_t b = (int32_t)cpu->registers[instruction.rt];

                    int64_t result = (int64_t)a * b;

                    cpu->lo = (uint32_t)result;
                    cpu->hi = (uint32_t)(result >> 32);

                    break;
                }

                case 25: {
                    // MULTU (Unsigned Multiply)

                    uint32_t a = (uint32_t)cpu->registers[instruction.rs];
                    uint32_t b = (uint32_t)cpu->registers[instruction.rt];

                    uint64_t result = (uint64_t)a * b;

                    cpu->lo = (uint32_t)result;
                    cpu->hi = (uint32_t)(result >> 32);

                    break;
                }

                case 26: {
                    // DIV (Signed Division)
                    int32_t a = (int32_t)cpu->registers[instruction.rs];
                    int32_t b = (int32_t)cpu->registers[instruction.rt];

                    if (b == 0 || (a == INT32_MIN && b == -1)) {
                        break;
                    }

                    int32_t quotient = a / b;
                    int32_t remainder = a % b;

                    cpu->lo = (uint32_t)quotient;
                    cpu->hi = (uint32_t)remainder;
                    break;
                }

                case 27: {
                    // DIVU (Unsigned Division)
                    uint32_t a = (uint32_t)cpu->registers[instruction.rs];
                    uint32_t b = (uint32_t)cpu->registers[instruction.rt];

                    if (b == 0) {
                        break;
                    }

                    uint32_t quotient = a / b;
                    uint32_t remainder = a % b;

                    cpu->lo = quotient;
                    cpu->hi = remainder;
                    break;
                }

                case 32: {
                    // ADD implementation
                    uint32_t a = cpu->registers[instruction.rs];
                    uint32_t b = cpu->registers[instruction.rt];
                    uint32_t result = a + b;

                    if (add_overflow_32(a, b, result)) {
                        cpu_raise_exception(cpu, EXCEPTION_OVERFLOW);
                        break;
                    }

                    cpu->registers[instruction.rd] = (int64_t)(int32_t)result;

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

                    if (sub_overflow_32(a, b, result)) {
                        cpu_raise_exception(cpu, EXCEPTION_OVERFLOW);
                        break;
                    }

                    cpu->registers[instruction.rd] = (int64_t)(int32_t)result;
                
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
                    cpu_raise_exception(cpu, EXCEPTION_RESERVED_INSTRUCTION);
                    break;
                }
            }

            break;
        }

        case 1: {
            // REGIMM instructions
            switch (instruction.rt) {
                case 0: {
                    // BLTZ (Branch Less Than Zero) implementation
                    if ((int64_t)cpu->registers[instruction.rs] < 0) {
                        cpu->branch_target = cpu->pc + ((int16_t)instruction.immediate * 4);
                        cpu->branch_pending = true;
                    }

                    break;
                }

                case 1: {
                    // BGEZ (Branch Greater/Equal to Zero) implementation
                    if ((int64_t)cpu->registers[instruction.rs] >= 0) {
                        cpu->branch_target = cpu->pc + ((int16_t)instruction.immediate * 4);
                        cpu->branch_pending = true;
                    }

                    break;
                }

                case 2: {
                    // BLTZL (Branch Less Than Zero Likely)
                    if ((int64_t)cpu->registers[instruction.rs] < 0) {
                        cpu->branch_target = cpu->pc + ((int16_t)instruction.immediate * 4);
                        cpu->branch_pending = true;
                    } else {
                        cpu->branch_likely_pending = true;
                    }

                    break;
                }

                case 3: {
                    // BGEZL (Branch Greater Than or Equal to Zero Likely)
                    if ((int64_t)cpu->registers[instruction.rs] >= 0) {
                        cpu->branch_target = cpu->pc + ((int16_t)instruction.immediate * 4);
                        cpu->branch_pending = true;
                    } else {
                        cpu->branch_likely_pending = true;
                    }

                    break;
                }

                case 16: {
                    // BLTZAL (Branch Less Than Zero and Link) implementation
                    if ((int64_t)cpu->registers[instruction.rs] < 0) {
                        cpu->registers[31] = cpu->pc + 4;

                        cpu->branch_target = cpu->pc + ((int16_t)instruction.immediate * 4);
                        cpu->branch_pending = true;
                    }

                    break;
                }

                case 17: {
                    // BGEZAL (Branch Greater Than or Equal to Zero and Link) implementation
                    if ((int64_t)cpu->registers[instruction.rs] >= 0) {
                        cpu->registers[31] = cpu->pc + 4;

                        cpu->branch_target = cpu->pc + ((int16_t)instruction.immediate * 4);
                        cpu->branch_pending = true;
                    }

                    break;
                }

                case 18: {
                    // BLTZALL (Branch Less Than Zero, Likely, Link)
                    if ((int64_t)cpu->registers[instruction.rs] < 0) {
                        cpu->registers[31] = cpu->pc + 4;

                        cpu->branch_target = cpu->pc + ((int16_t)instruction.immediate * 4);
                        cpu->branch_pending = true;
                    } else {
                        cpu->branch_likely_pending = true;
                    }

                    break;
                }

                case 19: {
                    // BGEZALL (Branch Greater Than or Equal to Zero, Likely, Link)
                    if ((int64_t)cpu->registers[instruction.rs] >= 0) {
                        cpu->registers[31] = cpu->pc + 4;
                        
                        cpu->branch_target = cpu->pc + ((int16_t)instruction.immediate * 4);
                        cpu->branch_pending = true;
                    } else {
                        cpu->branch_likely_pending = true;
                    }

                    break;
                }
            }

            break;
        }

        case 2: {
            // J (Jump) implementation
            cpu->branch_target = (cpu->pc & ~0x0FFFFFFFULL) | ((uint64_t)instruction.target << 2);

            cpu->branch_pending = true;

            break;
        }

        case 3: {
            // JAL (Jump and Link) implementation
            cpu->registers[31] = cpu->pc + 4;

            cpu->branch_target = (cpu->pc & ~0x0FFFFFFFULL) | ((uint64_t)instruction.target << 2);

            cpu->branch_pending = true;

            break;
        }

        case 4: {
            // BEQ (Branch if Equal)
            if (cpu->registers[instruction.rs] == cpu->registers[instruction.rt]) {
                cpu->branch_target = cpu->pc + ((int16_t)instruction.immediate * 4);
                cpu->branch_pending = true;
            }
            
            break;
        }

        case 5: {
            // BNE (Branch if Not Equal)
            if (cpu->registers[instruction.rs] != cpu->registers[instruction.rt]) {
                cpu->branch_target = cpu->pc + ((int16_t)instruction.immediate * 4);
                cpu->branch_pending = true;
            }

            break;
        }

        case 6: {
            // BLEZ (Branch Less Than or Equal to Zero)
            if ((int64_t)cpu->registers[instruction.rs] <= 0) {
                cpu->branch_target = cpu->pc + ((int16_t)instruction.immediate * 4);
                cpu->branch_pending = true;
            }

            break;
        }

        case 7: {
            // BGTZ (Branch if Greater Than Zero)
            if ((int64_t)cpu->registers[instruction.rs] > 0) {
                cpu->branch_target = cpu->pc + ((int16_t)instruction.immediate * 4);
                cpu->branch_pending = true;
            }

            break;
        }

        case 8: {
            // ADDI
            int16_t immediate = (int16_t)instruction.immediate;
            uint32_t a = (uint32_t)cpu->registers[instruction.rs];
            uint32_t b = (uint32_t)(int32_t)immediate;
            uint32_t result = a + b;

            if (add_overflow_32(a, b, result)) {
                cpu_raise_exception(cpu, EXCEPTION_OVERFLOW);
                break;
            }

            cpu->registers[instruction.rt] = (int64_t)(int32_t)result;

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

        case 10: {
            // SLTI (Set on Less than Immediate)
            if ((int64_t)cpu->registers[instruction.rs] < (int16_t)instruction.immediate) {
                cpu->registers[instruction.rt] = 1;
            } else {
                cpu->registers[instruction.rt] = 0;
            }

            break;
        }

        case 11: {
            // SLTIU (Set on Less than Immediate, Unsigned)
            if ((uint64_t)cpu->registers[instruction.rs] < (uint64_t)(int64_t)(int16_t)instruction.immediate) {
                cpu->registers[instruction.rt] = 1;
            } else {
                cpu->registers[instruction.rt] = 0;
            }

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

        case 16: {
            // MFC0, MTC0
            switch (instruction.rs) {
                case 0: {
                    // MFC0 (Move From COP0)
                    cpu->registers[instruction.rt] = (int64_t)(int32_t)cpu->cop0_registers[instruction.rd];

                    break;
                }

                case 4: {
                    // MTC0 (Move to COP0)
                    cpu->cop0_registers[instruction.rd] = (uint32_t)cpu->registers[instruction.rt];
                    break;
                }
            }

            break;
        }

        case 32: {
            // LB (Load Signed Byte)
            uint32_t address = (uint32_t)cpu->registers[instruction.rs] + (int16_t)instruction.immediate;
            uint8_t value = bus_read8(bus, address);
            cpu->registers[instruction.rt] = (int64_t)(int8_t)value;

            break;
        }

        case 33: {
            // LH (Load Halfword)
            uint32_t address = (uint32_t)cpu->registers[instruction.rs] + (int16_t)instruction.immediate;

            if (address & 0x1) {
                cpu->cop0_registers[COP0_BADVADDR] = address;
                cpu_raise_exception(cpu, EXCEPTION_ADDRESS_LOAD);
                break;
            }

            uint16_t value = bus_read16(bus, address);
            cpu->registers[instruction.rt] = (int64_t)(int16_t)value;

            break;
        }

        case 35: {
            // LW (Load Word)
            uint32_t address = (uint32_t)cpu->registers[instruction.rs] + (int16_t)instruction.immediate;

            if (address & 0x3) {
                cpu->cop0_registers[COP0_BADVADDR] = address;
                cpu_raise_exception(cpu, EXCEPTION_ADDRESS_LOAD);
                break;
            }

            uint32_t value = bus_read32(bus, address);
            cpu->registers[instruction.rt] = (int64_t)(int32_t)value;

            break;
        }

        case 36: {
            // LBU (Load Unsigned Byte)
            uint32_t address = (uint32_t)cpu->registers[instruction.rs] + (int16_t)instruction.immediate;
            uint8_t value = bus_read8(bus, address);
            cpu->registers[instruction.rt] = (int64_t)value;

            break;
        }

        case 37: {
            // LHU (Load Halfword Unsigned)
            uint32_t address = (uint32_t)cpu->registers[instruction.rs] + (int16_t)instruction.immediate;

            if (address & 0x1) {
                cpu->cop0_registers[COP0_BADVADDR] = address;
                cpu_raise_exception(cpu, EXCEPTION_ADDRESS_LOAD);
                break;
            }

            uint16_t value = bus_read16(bus, address);
            cpu->registers[instruction.rt] = (int64_t)value;

            break;
        }

        case 39: {
            // LWU (Load Word Unsigned)
            uint32_t address = (uint32_t)cpu->registers[instruction.rs] + (int16_t)instruction.immediate;

            if (address & 0x3) {
                cpu->cop0_registers[COP0_BADVADDR] = address;
                cpu_raise_exception(cpu, EXCEPTION_ADDRESS_LOAD);
                break;
            }

            uint32_t value = bus_read32(bus, address);
            cpu->registers[instruction.rt] = (int64_t)value;

            break;
        }

        case 40: {
            // SB (Store Byte)
            uint32_t address = (uint32_t)cpu->registers[instruction.rs] + (int16_t)instruction.immediate;
            uint64_t value = cpu->registers[instruction.rt];
            bus_write8(bus, address, value);

            break;
        }

        case 41: {
            // SH (Store Halfword)
            uint32_t address = (uint32_t)cpu->registers[instruction.rs] + (int16_t)instruction.immediate;

            if (address & 0x1) {
                cpu->cop0_registers[COP0_BADVADDR] = address;
                cpu_raise_exception(cpu, EXCEPTION_ADDRESS_STORE);
                break;
            }

            uint64_t value = cpu->registers[instruction.rt];
            bus_write16(bus, address, value);

            break;
        }

        case 43: {
            // SW (Store Word)
            uint32_t address = (uint32_t)cpu->registers[instruction.rs] + (int16_t)instruction.immediate;

            if (address & 0x3) {
                cpu->cop0_registers[COP0_BADVADDR] = address;
                cpu_raise_exception(cpu, EXCEPTION_ADDRESS_STORE);
                break;
            }

            uint64_t value = cpu->registers[instruction.rt];
            bus_write32(bus, address, value);

            break;
        }

        case 55: {
            // LD (Load Doubleword)
            uint32_t address = (uint32_t)cpu->registers[instruction.rs] + (int16_t)instruction.immediate;

            if (address & 0x7) {
                cpu->cop0_registers[COP0_BADVADDR] = address;
                cpu_raise_exception(cpu, EXCEPTION_ADDRESS_LOAD);
                break;
            }

            uint64_t value = bus_read64(bus, address);
            cpu->registers[instruction.rt] = value;

            break;
        }

        case 63: {
            // SD (Store Doubleword)
            uint32_t address = (uint32_t)cpu->registers[instruction.rs] + (int16_t)instruction.immediate;

            if (address & 0x7) {
                cpu->cop0_registers[COP0_BADVADDR] = address;
                cpu_raise_exception(cpu, EXCEPTION_ADDRESS_STORE);
                break;
            }

            uint64_t value = cpu->registers[instruction.rt];
            bus_write64(bus, address, value);

            break;
        }
        
        default: {
            cpu_raise_exception(cpu, EXCEPTION_RESERVED_INSTRUCTION);
            break;
        }
    }

    if (cpu->branch_pending && !was_branch_pending) {
        cpu->branch_instruction_address = cpu->current_instruction_address;
    }

    cpu->registers[0] = 0;

    if (cpu->exception_occurred) {
        cpu->registers[0] = 0;
        return;
    }

    if (was_branch_pending) {
        cpu->pc = pending_target;
    }

}