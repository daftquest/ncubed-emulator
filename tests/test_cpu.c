#include <stdio.h>
#include <assert.h>

#include "../src/cpu/cpu.h"
#include "../src/memory/memory.h"
#include "../src/memory/bus.h"
#include "../src/cartridge/cartridge.h"

void test_cpu_raise_exception(void) {
    struct CPU cpu;
    cpu_init(&cpu);

    cpu.current_instruction_address = 0x80001000;

    cpu_raise_exception(&cpu, EXCEPTION_SYSCALL);

    assert(cpu.cop0_registers[COP0_EPC] == 0x80001000);
    assert(((cpu.cop0_registers[COP0_CAUSE] & CAUSE_EXCCODE) >> 2)
           == EXCEPTION_SYSCALL);
    assert((cpu.cop0_registers[COP0_STATUS] & STATUS_EXL) != 0);
    assert(cpu.pc == EXCEPTION_VECTOR);
    assert(cpu.exception_occurred == true);
}

void test_cpu_delay_slot_exception(void) {
    struct CPU cpu;
    cpu_init(&cpu);

    cpu.current_instruction_address = 0x80001000;
    cpu.branch_instruction_address = 0x80001000;
    cpu.instruction_in_delay_slot = true;

    cpu_raise_exception(&cpu, EXCEPTION_OVERFLOW);

    assert(cpu.cop0_registers[COP0_EPC] == 0x80001000);
    assert((cpu.cop0_registers[COP0_CAUSE] & CAUSE_BD) != 0);

    assert(((cpu.cop0_registers[COP0_CAUSE] & CAUSE_EXCCODE) >> 2)
           == EXCEPTION_OVERFLOW);

    assert(cpu.pc == EXCEPTION_VECTOR);
}

void test_cpu_nested_exception(void) {
    struct CPU cpu;
    cpu_init(&cpu);

    // Simulate an existing exception.
    cpu.cop0_registers[COP0_STATUS] |= STATUS_EXL;
    cpu.cop0_registers[COP0_EPC] = 0x80001000;

    // Raise another exception.
    cpu.current_instruction_address = 0x80002000;
    cpu_raise_exception(&cpu, EXCEPTION_BREAKPOINT);

    // Original EPC should remain unchanged.
    assert(cpu.cop0_registers[COP0_EPC] == 0x80001000);

    // New exception code should still be recorded.
    assert(((cpu.cop0_registers[COP0_CAUSE] & CAUSE_EXCCODE) >> 2)
           == EXCEPTION_BREAKPOINT);

    // Exception handler address should be selected again.
    assert(cpu.pc == EXCEPTION_VECTOR);
}

void test_cpu_syscall(void) {
    struct CPU cpu;
    cpu_init(&cpu);

    cpu.current_instruction_address = 0x80001000;

    struct DecodedInstruction instruction = {0};
    instruction.opcode = 0;
    instruction.funct = 12;

    cpu_execute_instruction(&cpu, NULL, instruction);

    assert(cpu.exception_occurred == true);
    assert(cpu.pc == EXCEPTION_VECTOR);

    assert(cpu.cop0_registers[COP0_EPC] == 0x80001000);

    assert(((cpu.cop0_registers[COP0_CAUSE] & CAUSE_EXCCODE) >> 2)
           == EXCEPTION_SYSCALL);
}

void test_cpu_break(void) {
    struct CPU cpu;
    cpu_init(&cpu);

    cpu.current_instruction_address = 0x80002000;

    struct DecodedInstruction instruction = {0};
    instruction.opcode = 0;
    instruction.funct = 13;

    cpu_execute_instruction(&cpu, NULL, instruction);

    assert(cpu.exception_occurred == true);
    assert(cpu.pc == EXCEPTION_VECTOR);

    assert(cpu.cop0_registers[COP0_EPC] == 0x80002000);

    assert(((cpu.cop0_registers[COP0_CAUSE] & CAUSE_EXCCODE) >> 2)
           == EXCEPTION_BREAKPOINT);
}

void test_cpu_add_overflow(void) {
    struct CPU cpu;
    cpu_init(&cpu);

    cpu.current_instruction_address = 0x80003000;

    // INT32_MAX + 1 causes signed overflow.
    cpu.registers[1] = 0x7FFFFFFF;
    cpu.registers[2] = 1;

    struct DecodedInstruction instruction = {0};
    instruction.opcode = 0;
    instruction.rs = 1;
    instruction.rt = 2;
    instruction.rd = 3;
    instruction.funct = 32;

    cpu_execute_instruction(&cpu, NULL, instruction);

    assert(cpu.exception_occurred == true);
    assert(cpu.cop0_registers[COP0_EPC] == 0x80003000);
    assert(cpu.pc == EXCEPTION_VECTOR);

    assert(((cpu.cop0_registers[COP0_CAUSE] & CAUSE_EXCCODE) >> 2)
           == EXCEPTION_OVERFLOW);
}

void test_cpu_sub_overflow(void) {
    struct CPU cpu;
    cpu_init(&cpu);

    cpu.current_instruction_address = 0x80004000;

    cpu.registers[1] = 0x80000000;
    cpu.registers[2] = 1;

    struct DecodedInstruction instruction = {0};
    instruction.opcode = 0;
    instruction.rs = 1;
    instruction.rt = 2;
    instruction.rd = 3;
    instruction.funct = 34;

    cpu_execute_instruction(&cpu, NULL, instruction);

    assert(cpu.exception_occurred == true);
    assert(cpu.cop0_registers[COP0_EPC] == 0x80004000);
    assert(cpu.pc == EXCEPTION_VECTOR);

    assert(((cpu.cop0_registers[COP0_CAUSE] & CAUSE_EXCCODE) >> 2)
           == EXCEPTION_OVERFLOW);

    assert(cpu.registers[3] == 0);
}

void test_cpu_addi_overflow(void) {
    struct CPU cpu;
    cpu_init(&cpu);

    cpu.current_instruction_address = 0x80005000;

    // INT32_MAX + 1 causes signed overflow.
    cpu.registers[1] = 0x7FFFFFFF;

    struct DecodedInstruction instruction = {0};
    instruction.opcode = 8;
    instruction.rs = 1;
    instruction.rt = 2;
    instruction.immediate = 1;

    cpu_execute_instruction(&cpu, NULL, instruction);

    assert(cpu.exception_occurred == true);
    assert(cpu.cop0_registers[COP0_EPC] == 0x80005000);
    assert(cpu.pc == EXCEPTION_VECTOR);

    assert(((cpu.cop0_registers[COP0_CAUSE] & CAUSE_EXCCODE) >> 2)
           == EXCEPTION_OVERFLOW);

    assert(cpu.registers[2] == 0);
}

void test_cpu_reserved_instruction(void) {
    struct CPU cpu;
    cpu_init(&cpu);

    cpu.current_instruction_address = 0x80006000;

    struct DecodedInstruction instruction = {0};

    instruction.opcode = 30;

    cpu_execute_instruction(&cpu, NULL, instruction);

    assert(cpu.exception_occurred == true);
    assert(cpu.pc == EXCEPTION_VECTOR);
    assert(cpu.cop0_registers[COP0_EPC] == 0x80006000);

    assert(((cpu.cop0_registers[COP0_CAUSE] & CAUSE_EXCCODE) >> 2)
           == EXCEPTION_RESERVED_INSTRUCTION);
}

void test_cpu_reserved_rtype(void) {
    struct CPU cpu;
    cpu_init(&cpu);

    cpu.current_instruction_address = 0x80007000;

    struct DecodedInstruction instruction = {0};
    instruction.opcode = 0;
    instruction.funct = 63;

    cpu_execute_instruction(&cpu, NULL, instruction);

    assert(cpu.exception_occurred == true);
    assert(cpu.pc == EXCEPTION_VECTOR);
    assert(cpu.cop0_registers[COP0_EPC] == 0x80007000);

    assert(((cpu.cop0_registers[COP0_CAUSE] & CAUSE_EXCCODE) >> 2)
           == EXCEPTION_RESERVED_INSTRUCTION);
}

void test_cpu_lw_address_error(void) {
    struct CPU cpu;
    struct Bus bus;

    cpu_init(&cpu);
    bus_init(&bus);

    cpu.registers[1] = 0x100;
    cpu.current_instruction_address = 0x80000000;

    struct DecodedInstruction instruction = {
        .opcode = 35,
        .rs = 1,
        .rt = 2,
        .immediate = 1
    };

    cpu_execute_instruction(&cpu, &bus, instruction);

    assert(cpu.exception_occurred == true);
    assert(cpu.cop0_registers[COP0_BADVADDR] == 0x101);
    assert(cpu.cop0_registers[COP0_EPC] == 0x80000000);
    assert(cpu.pc == EXCEPTION_VECTOR);

    bus_destroy(&bus);
}

void test_address_error(uint8_t opcode, enum ExceptionCode expected_exception) {
    struct CPU cpu;
    struct Bus bus;

    cpu_init(&cpu);
    bus_init(&bus);

    // Set up an address that is not properly aligned
    cpu.registers[1] = 0x100;
    cpu.current_instruction_address = 0x80000000;

    struct DecodedInstruction instruction = {
        .opcode = opcode,
        .rs = 1,
        .rt = 2,
        .immediate = 1
    };

    cpu_execute_instruction(&cpu, &bus, instruction);

    // Verify exception occurred
    assert(cpu.exception_occurred == true);

    // Verify BadVAddr contains the attempted address
    assert(cpu.cop0_registers[COP0_BADVADDR] == 0x101);

    // Verify exception code
    assert((cpu.cop0_registers[COP0_CAUSE] & CAUSE_EXCCODE)
           == ((uint64_t)expected_exception << 2));

    // Verify exception vector
    assert(cpu.pc == EXCEPTION_VECTOR);

    bus_destroy(&bus);
}

int main(void) {
    struct CPU cpu;
    cpu_init(&cpu);

    struct Bus bus;

    if (!bus_init(&bus)) {
        return 1;
    }

    assert(cpu.pc == 0);
    for (int i = 0; i < 32; i++) {
        assert(cpu.registers[i] == 0);
    }

    // Cartridge-loading test

    if (!cartridge_load(&bus.cartridge, "roms/test.z64")) {
        printf("Failed to load ROM.\n");
        bus_destroy(&bus);
        return 1;
    }

    memory_write32(&bus.memory, 0, 0x20080005);
    memory_write32(&bus.memory, 4, 0x2409000A);
    memory_write32(&bus.memory, 8, 0x01095020);
    memory_write32(&bus.memory, 12, 0x20000005);

    cpu.pc = 0;

    // ADDI
    uint32_t instruction = cpu_fetch_instruction(&cpu, &bus);
    struct DecodedInstruction decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    // ADDIU
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    // ADD
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    // Changing-$zero test
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[8] == 5);
    assert(cpu.registers[9] == 10);
    assert(cpu.registers[10] == 15);
    assert(cpu.registers[0] == 0);

    // Test ADDI overflow
    cpu.registers[8] = 0x7FFFFFFF;
    cpu.registers[9] = 123;

    memory_write32(&bus.memory, 12, 0x25090001);

    cpu.pc = 12;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu.exception_occurred = false;

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.exception_occurred == false);
    assert(cpu.registers[9] == 0xFFFFFFFF80000000ULL);

    // Test ADD overflow
    cpu.registers[8] = 0x7FFFFFFF;
    cpu.registers[9] = 1;
    cpu.registers[10] = 123;

    memory_write32(&bus.memory, 20, 0x01095020);

    cpu.pc = 20;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu.exception_occurred = false;

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.exception_occurred == true);
    assert(cpu.registers[10] == 123);

    // Test ADDU overflow behavior
    cpu.registers[8] = 0x7FFFFFFF;
    cpu.registers[9] = 1;
    cpu.registers[10] = 123;

    memory_write32(&bus.memory, 24, 0x01095021);

    cpu.pc = 24;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu.exception_occurred = false;

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.exception_occurred == false);
    assert(cpu.registers[10] == 0xFFFFFFFF80000000ULL);

    // SUB tests
    cpu.registers[8] = 20;
    cpu.registers[9] = 5;
    cpu.registers[10] = 0;

    memory_write32(&bus.memory, 28, 0x01095022);

    cpu.pc = 28;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu.exception_occurred = false;
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.exception_occurred == false);
    assert(cpu.registers[10] == 15);

    cpu.registers[8] = 0x80000000;
    cpu.registers[9] = 1;
    cpu.registers[10] = 123;

    memory_write32(&bus.memory, 32, 0x01095022);

    cpu.pc = 32;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu.exception_occurred = false;
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.exception_occurred == true);
    assert(cpu.registers[10] == 123);

    // SUBU tests
    cpu.registers[8] = 20;
    cpu.registers[9] = 5;
    cpu.registers[10] = 0;

    memory_write32(&bus.memory, 36, 0x01095023);

    cpu.pc = 36;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu.exception_occurred = false;
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.exception_occurred == false);
    assert(cpu.registers[10] == 15);

    cpu.registers[8] = 0x80000000;
    cpu.registers[9] = 1;
    cpu.registers[10] = 123;

    memory_write32(&bus.memory, 40, 0x01095023);

    cpu.pc = 40;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu.exception_occurred = false;
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.exception_occurred == false);
    assert(cpu.registers[10] == 0x000000007FFFFFFFULL);

    // AND test
    cpu.registers[8] = 0xF0F0;
    cpu.registers[9] = 0x0FF0;

    memory_write32(&bus.memory, 44, 0x01095024);

    cpu.pc = 44;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[10] == 0x00F0);

    // OR test
    cpu.registers[8] = 0xFF00;
    cpu.registers[9] = 0xF0F0;

    memory_write32(&bus.memory, 48, 0x01095025);

    cpu.pc = 48;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[10] == 0xFFF0);

    // XOR test
    cpu.registers[8] = 0xFF00;
    cpu.registers[9] = 0xF0F0;

    memory_write32(&bus.memory, 52, 0x01095026);

    cpu.pc = 52;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[10] == 0x0FF0);

    // NOR test
    cpu.registers[8] = 0xFF00;
    cpu.registers[9] = 0xF0F0;

    memory_write32(&bus.memory, 56, 0x01095027);

    cpu.pc = 56;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[10] == 0xFFFFFFFFFFFF000FULL);

    // ANDI test
    cpu.registers[8] = 0xF0F0;

    memory_write32(&bus.memory, 60, 0x310A0FF0);

    cpu.pc = 60;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[10] == 0x00000000000000F0);

    // ORI test
    cpu.registers[8] = 0xF0F0;

    memory_write32(&bus.memory, 64, 0x350A0FF0);

    cpu.pc = 64;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[10] == 0x000000000000FFF0);

    // XORI test
    cpu.registers[8] = 0xFF00;

    memory_write32(&bus.memory, 68, 0x390A0FF0);

    cpu.pc = 68;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[10] == 0x000000000000F0F0);

    // LUI test #1
    memory_write32(&bus.memory, 72, 0x3C081234);

    cpu.pc = 72;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[8] == 0x0000000012340000ULL);

    // LUI test #2
    memory_write32(&bus.memory, 76, 0x3C08F234);

    cpu.pc = 76;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[8] == 0xFFFFFFFFF2340000ULL);

    // SLT negative number test
    cpu.registers[8] = -5;
    cpu.registers[9] = 10;

    memory_write32(&bus.memory, 80, 0x0109502A);

    cpu.pc = 80;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[10] == 1);

    // SLT negative number test
    cpu.registers[8] = 5;
    cpu.registers[9] = 10;

    memory_write32(&bus.memory, 84, 0x0109502B);

    cpu.pc = 84;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[10] == 1);

    // SLL test
    cpu.registers[8] = 5;

    memory_write32(&bus.memory, 88, 0x00084900);

    cpu.pc = 88;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 0x0000000000000050);

    // SRL test
    cpu.registers[8] = 0x80000000;

    memory_write32(&bus.memory, 92, 0x00084902);

    cpu.pc = 92;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 0x0000000008000000ULL);

    // SRA test
    cpu.registers[8] = 0xF0000000;

    memory_write32(&bus.memory, 96, 0x00084903);

    cpu.pc = 96;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 0xFFFFFFFFFF000000ULL);

    // SLLV test
    cpu.registers[8] = 5;
    cpu.registers[10] = 37;

    memory_write32(&bus.memory, 100, 0x01084804);

    cpu.pc = 100;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 160);

    // SRLV test
    cpu.registers[8] = 0x80000000;
    cpu.registers[10] = 4;

    memory_write32(&bus.memory, 104, 0x01484806);

    cpu.pc = 104;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 0x0000000008000000ULL);

    // SRAV test
    cpu.registers[8] = 0xF0000000;
    cpu.registers[10] = 4;

    memory_write32(&bus.memory, 108, 0x01484807);

    cpu.pc = 108;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 0xFFFFFFFFFF000000ULL);

    // J test
    memory_write32(&bus.memory, 112, 0x08000800);
    memory_write32(&bus.memory, 116, 0x2408002A);

    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.pc == 116);
    assert(cpu.branch_pending == true);
    assert(cpu.branch_target == 0x2000);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[8] == 42);
    assert(cpu.pc == 0x2000);
    assert(cpu.branch_pending == false);

    // JAL test
    memory_write32(&bus.memory, 112, 0x0C000800); // JAL 0x2000
    memory_write32(&bus.memory, 116, 0x2408002A); // ADDIU $t0, $zero, 42

    cpu.pc = 112;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[31] == 120);  // Return address
    assert(cpu.pc == 116);             // Delay slot address
    assert(cpu.branch_pending == true);
    assert(cpu.branch_target == 0x2000);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[8] == 42);
    assert(cpu.pc == 0x2000);
    assert(cpu.branch_pending == false);

    // JR test

    memory_write32(&bus.memory, 112, 0x03E00008); // JR $ra
    memory_write32(&bus.memory, 116, 0x2408002A); // ADDIU $t0, $zero, 42

    cpu.registers[31] = 0x2000;

    cpu.pc = 112;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.pc == 116);
    assert(cpu.branch_pending == true);
    assert(cpu.branch_target == 0x2000);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[8] == 42);
    assert(cpu.pc == 0x2000);
    assert(cpu.branch_pending == false);

    // JALR test
    memory_write32(&bus.memory, 112, 0x0100F809); // JALR $ra, $t0
    memory_write32(&bus.memory, 116, 0x2408002A); // ADDIU $t0, $zero, 42

    cpu.registers[8] = 0x2000;
    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[8] == 42);
    assert(cpu.pc == 0x2000);
    assert(cpu.branch_pending == false);

    // BEQ test
    cpu_init(&cpu);
    memory_write32(&bus.memory, 112, 0x11090003); // BEQ $t0, $t1, +3
    memory_write32(&bus.memory, 116, 0x2408000A); // ADDIU $t0, $zero, 10 (delay slot)

    cpu.registers[8] = 5;
    cpu.registers[9] = 5;
    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.pc == 116);
    assert(cpu.branch_target == 128);
    assert(cpu.branch_pending == true);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[8] == 10);
    assert(cpu.pc == 128);
    assert(cpu.branch_pending == false);

    // BEQ test #2
    cpu_init(&cpu);
    memory_write32(&bus.memory, 112, 0x11090003); // BEQ $t0, $t1, +3
    memory_write32(&bus.memory, 116, 0x2408000A); // ADDIU $t0, $zero, 10

    cpu.registers[8] = 5;
    cpu.registers[9] = 7;
    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[8] == 10);
    assert(cpu.pc == 120);
    assert(cpu.branch_pending == false);

    // BNE test
    cpu_init(&cpu);
    memory_write32(&bus.memory, 112, 0x15090003); // BNE $t0, $t1, +3
    memory_write32(&bus.memory, 116, 0x2408000A); // ADDIU $t0, $zero, 10

    cpu.registers[8] = 5;
    cpu.registers[9] = 7;
    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[8] == 10);
    assert(cpu.pc == 128);
    assert(cpu.branch_pending == false);

    // BLEZ test
    cpu_init(&cpu);
    memory_write32(&bus.memory, 112, 0x19000003); // BLEZ $t0, +3
    memory_write32(&bus.memory, 116, 0x2409002A); // ADDIU $t1, $zero, 42

    cpu.registers[8] = -5;
    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.branch_pending == true);
    assert(cpu.branch_target == 128);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 42);
    assert(cpu.pc == 128);
    assert(cpu.branch_pending == false);

    // BLEZ test #2
    cpu_init(&cpu);
    memory_write32(&bus.memory, 112, 0x19000003); // BLEZ $t0, +3
    memory_write32(&bus.memory, 116, 0x2409002A); // ADDIU $t1, $zero, 42

    cpu.registers[8] = 0;
    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.branch_pending == true);
    assert(cpu.branch_target == 128);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 42);
    assert(cpu.pc == 128);
    assert(cpu.branch_pending == false);

    // BLEZ test #3
    cpu_init(&cpu);
    memory_write32(&bus.memory, 112, 0x19000003); // BLEZ $t0, +3
    memory_write32(&bus.memory, 116, 0x2409002A); // ADDIU $t1, $zero, 42

    cpu.registers[8] = 5;
    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.branch_pending == false);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 42);
    assert(cpu.pc == 120);
    assert(cpu.branch_pending == false);

    // BGTZ
    cpu_init(&cpu);
    memory_write32(&bus.memory, 112, 0x1D000003); // BGTZ $t0, +3
    memory_write32(&bus.memory, 116, 0x2409002A); // ADDIU $t1, $zero, 42

    cpu.registers[8] = -5;
    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.branch_pending == false);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 42);
    assert(cpu.pc == 120);
    assert(cpu.branch_pending == false);

    // BGTZ test #2
    cpu_init(&cpu);
    memory_write32(&bus.memory, 112, 0x1D000003); // BGTZ $t0, +3
    memory_write32(&bus.memory, 116, 0x2409002A); // ADDIU $t1, $zero, 42

    cpu.registers[8] = -0;
    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.branch_pending == false);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 42);
    assert(cpu.pc == 120);
    assert(cpu.branch_pending == false);

    // BGTZ test #3
    cpu_init(&cpu);
    memory_write32(&bus.memory, 112, 0x1D000003); // BGTZ $t0, +3
    memory_write32(&bus.memory, 116, 0x2409002A); // ADDIU $t1, $zero, 42

    cpu.registers[8] = 5;
    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.branch_target == 128);
    assert(cpu.branch_pending == true);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 42);
    assert(cpu.pc == 128);
    assert(cpu.branch_pending == false);

    // BLTZ test
    cpu_init(&cpu);
    memory_write32(&bus.memory, 112, 0x05000003); // BLTZ $t0, +3

    cpu.registers[8] = -5;
    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.branch_target == 128);
    assert(cpu.branch_pending == true);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 42);
    assert(cpu.pc == 128);
    assert(cpu.branch_pending == false);

    // BLTZ test #2
    cpu_init(&cpu);
    memory_write32(&bus.memory, 112, 0x05000003); // BLTZ $t0, +3

    cpu.registers[8] = 0;
    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.branch_pending == false);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 42);
    assert(cpu.pc == 120);
    assert(cpu.branch_pending == false);

    // BLTZ test #3
    cpu_init(&cpu);
    memory_write32(&bus.memory, 112, 0x05000003); // BLTZ $t0, +3

    cpu.registers[8] = 5;
    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.branch_pending == false);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 42);
    assert(cpu.pc == 120);
    assert(cpu.branch_pending == false);

    // BGEZ test
    cpu_init(&cpu);
    memory_write32(&bus.memory, 112, 0x05010003); // BGEZ $t0, +3
    memory_write32(&bus.memory, 116, 0x2409002A); // ADDIU $t1, $zero, 42 (delay slot)

    cpu.registers[8] = -5;
    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.branch_pending == false);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 42);
    assert(cpu.pc == 120);
    assert(cpu.branch_pending == false);

    // BGEZ test #2
    cpu_init(&cpu);
    memory_write32(&bus.memory, 112, 0x05010003); // BGEZ $t0, +3
    memory_write32(&bus.memory, 116, 0x2409002A); // ADDIU $t1, $zero, 42 (delay slot)

    cpu.registers[8] = 0;
    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.branch_target == 128);
    assert(cpu.branch_pending == true);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 42);
    assert(cpu.pc == 128);
    assert(cpu.branch_pending == false);

    // BGEZ test #3
    cpu_init(&cpu);
    memory_write32(&bus.memory, 112, 0x05010003); // BGEZ $t0, +3
    memory_write32(&bus.memory, 116, 0x2409002A); // ADDIU $t1, $zero, 42 (delay slot)

    cpu.registers[8] = 5;
    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.branch_target == 128);
    assert(cpu.branch_pending == true);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 42);
    assert(cpu.pc == 128);
    assert(cpu.branch_pending == false);

    // BLTZAL test
    cpu_init(&cpu);
    memory_write32(&bus.memory, 112, 0x05100003); // BLTZAL $t0, +3
    memory_write32(&bus.memory, 116, 0x2409002A); // Delay slot

    cpu.registers[8] = -5;
    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.branch_target == 128);
    assert(cpu.branch_pending == true);
    assert(cpu.registers[31] == 120);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 42);
    assert(cpu.pc == 128);
    assert(cpu.branch_pending == false);

    // BGEZAL test
    cpu_init(&cpu);
    memory_write32(&bus.memory, 112, 0x05110003); // BGEZAL $t0, +3
    memory_write32(&bus.memory, 116, 0x2409002A); // Delay slot

    cpu.registers[8] = 0;
    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.branch_target == 128);
    assert(cpu.branch_pending == true);
    assert(cpu.registers[31] == 120);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 42);
    assert(cpu.pc == 128);
    assert(cpu.branch_pending == false);

    // BLTZL test
    cpu_init(&cpu);
    memory_write32(&bus.memory, 112, 0x05020003); // BLTZL $t0, +3
    memory_write32(&bus.memory, 116, 0x2409002A); // ADDIU $t1, $zero, 42

    cpu.registers[8] = -5;
    cpu.pc = 112;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.branch_target == 128);
    assert(cpu.branch_pending == true);

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 42);
    assert(cpu.pc == 128);
    assert(cpu.branch_pending == false);

    //MFHI test
    cpu_init(&cpu);

    cpu.hi = 0x123456789ABCDEF0;
    cpu.pc = 112;

    memory_write32(&bus.memory, 112, 0x00004010); // MFHI $t0

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[8] == 0x123456789ABCDEF0);

    //MFLO test
    cpu_init(&cpu);

    cpu.lo = 0xFEDCBA9876543210;
    cpu.pc = 112;

    memory_write32(&bus.memory, 112, 0x00004812); // MFLO $t1

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 0xFEDCBA9876543210);

    // MULT test
    cpu_init(&cpu);

    cpu.registers[8] = 10;
    cpu.registers[9] = 20;
    cpu.pc = 112;

    memory_write32(&bus.memory, 112, 0x01090018); // MULT $t0, $t1

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.lo == 200);
    assert(cpu.hi == 0);

    // MULT test #2
    cpu_init(&cpu);

    cpu.registers[8] = -10;
    cpu.registers[9] = 20;
    cpu.pc = 112;

    memory_write32(&bus.memory, 112, 0x01090018); // MULT $t0, $t1

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.lo == 0xFFFFFF38);
    assert(cpu.hi == 0xFFFFFFFF);

    // MULTU test
    cpu_init(&cpu);

    cpu.registers[8] = 10;
    cpu.registers[9] = 20;
    cpu.pc = 112;

    memory_write32(&bus.memory, 112, 0x01090019); // MULTU $t0, $t1

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.lo == 200);
    assert(cpu.hi == 0);

    // MULTU test #2
    cpu_init(&cpu);

    cpu.registers[8] = 0xFFFFFFFF;
    cpu.registers[9] = 2;
    cpu.pc = 112;

    memory_write32(&bus.memory, 112, 0x01090019); // MULTU $t0, $t1

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.lo == 0xFFFFFFFE);
    assert(cpu.hi == 1);

    // SW -> LW round-trip test
    cpu_init(&cpu);

    cpu.registers[8] = 0x12345678;  // $t0: value to store
    cpu.registers[9] = 0;           // $t1: destination register
    cpu.registers[10] = 100;        // $t2: memory address
    
    memory_write32(&bus.memory, 0, 0xAD480000);
    memory_write32(&bus.memory, 4, 0x8D490000);

    cpu.pc = 0;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(bus_read32(&bus, 100) == 0x12345678);

    cpu.pc = 4;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 0x12345678);

    // LB test
    bus_write8(&bus, 100, 0xFF);

    cpu.registers[10] = 100; // $t2: memory address
    cpu.registers[9] = 0;     // $t1: destination

    memory_write32(&bus.memory, 8, 0x81490000); // LB $t1, 0($t2)

    cpu.pc = 8;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 0xFFFFFFFFFFFFFFFFULL);

    // LBU test
    bus_write8(&bus, 100, 0xFF);

    cpu.registers[10] = 100; // $t2: memory address
    cpu.registers[9] = 0;     // $t1: destination

    memory_write32(&bus.memory, 8, 0x91490000); // LBU $t1, 0($t2)

    cpu.pc = 8;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 0xFF);

    // LH test
    bus_write16(&bus, 100, 0xFFFF);

    cpu.registers[10] = 100;
    cpu.registers[9] = 0;

    memory_write32(&bus.memory, 12, 0x85490000); // LH $t1, 0($t2)

    cpu.pc = 12;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 0xFFFFFFFFFFFFFFFFULL);

    // LHU test
    cpu.registers[9] = 0;

    memory_write32(&bus.memory, 16, 0x95490000); // LHU $t1, 0($t2)

    cpu.pc = 16;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 0xFFFF);

    // LW test
    bus_write32(&bus, 100, 0xFFFFFFFF);

    cpu.registers[10] = 100;
    cpu.registers[9] = 0;

    memory_write32(&bus.memory, 20, 0x8D490000); // LW $t1, 0($t2)

    cpu.pc = 20;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 0xFFFFFFFFFFFFFFFFULL);

    // LWU test
    cpu.registers[9] = 0;

    memory_write32(&bus.memory, 24, 0x9D490000); // LWU $t1, 0($t2)

    cpu.pc = 24;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 0xFFFFFFFFULL);

    // LD test
    bus_write64(&bus, 104, 0x123456789ABCDEF0ULL);

    cpu.registers[10] = 104;
    cpu.registers[9] = 0;

    memory_write32(&bus.memory, 28, 0xDD490000); // LD $t1, 0($t2)

    cpu.pc = 28;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 0x123456789ABCDEF0ULL);

    // SB test
    cpu.registers[8] = 0x12345678;
    cpu.registers[10] = 100;

    memory_write32(&bus.memory, 32, 0xA1480000); // SB $t0, 0($t2)

    cpu.pc = 32;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(bus_read8(&bus, 100) == 0x78);

    // SH test
    cpu.registers[8] = 0x12345678;

    memory_write32(&bus.memory, 36, 0xA5480000); // SH $t0, 0($t2)

    cpu.pc = 36;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(bus_read16(&bus, 100) == 0x5678);

    // SW test
    cpu.registers[8] = 0x12345678;

    memory_write32(&bus.memory, 40, 0xAD480000); // SW $t0, 0($t2)

    cpu.pc = 40;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(bus_read32(&bus, 100) == 0x12345678);

    // SD test
    cpu.registers[8] = 0x123456789ABCDEF0ULL;
    cpu.registers[10] = 104;

    memory_write32(&bus.memory, 44, 0xFD480000); // SD $t0, 0($t2)

    cpu.pc = 44;

    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(bus_read64(&bus, 104) == 0x123456789ABCDEF0ULL);

    // Test MFC0
    cpu_init(&cpu);

    cpu.cop0_registers[COP0_STATUS] = 0x12345678;

    decoded = cpu_decode_instruction(0x40096000);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 0x12345678);

    // Test MTC0
    cpu_init(&cpu);

    cpu.registers[8] = 0x12345678;

    decoded = cpu_decode_instruction(0x40886000);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.cop0_registers[COP0_STATUS] == 0x12345678);

    // Test MFC0 sign extension
    cpu_init(&cpu);

    cpu.cop0_registers[COP0_STATUS] = 0x80000000;

    decoded = cpu_decode_instruction(0x40096000);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.registers[9] == 0xFFFFFFFF80000000ULL);

    // Test MTC0 truncation
    cpu_init(&cpu);

    cpu.registers[8] = 0x12345678ABCDEF01ULL;

    decoded = cpu_decode_instruction(0x40886000);
    cpu_execute_instruction(&cpu, &bus, decoded);

    assert(cpu.cop0_registers[COP0_STATUS] == 0xABCDEF01);

    test_cpu_raise_exception();
    test_cpu_delay_slot_exception();
    test_cpu_nested_exception();
    test_cpu_syscall();
    test_cpu_break();
    test_cpu_add_overflow();
    test_cpu_sub_overflow();
    test_cpu_addi_overflow();
    test_cpu_reserved_instruction();
    test_cpu_reserved_rtype();
    test_cpu_lw_address_error();

    test_address_error(33, EXCEPTION_ADDRESS_LOAD);
    test_address_error(37, EXCEPTION_ADDRESS_LOAD);
    test_address_error(43, EXCEPTION_ADDRESS_STORE);
    test_address_error(41, EXCEPTION_ADDRESS_STORE);
    test_address_error(55, EXCEPTION_ADDRESS_LOAD);
    test_address_error(39, EXCEPTION_ADDRESS_LOAD);
    test_address_error(63, EXCEPTION_ADDRESS_STORE);

    printf("All CPU tests passed!\n");
    bus_destroy(&bus);
}