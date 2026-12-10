#include <stdio.h>
#include <SDL2/SDL.h>
#include <assert.h>

#include "cpu/cpu.h"
#include "memory/memory.h"
#include "memory/bus.h"
#include "cartridge/cartridge.h"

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
        return 1;
    }

    memory_write32(&bus.memory, 0, 0x20080005);
    memory_write32(&bus.memory, 4, 0x2409000A);
    memory_write32(&bus.memory, 8, 0x01095020);
    memory_write32(&bus.memory, 12, 0x20000005);;

    cpu.pc = 0;

    // ADDI
    uint32_t instruction = cpu_fetch_instruction(&cpu, &bus);
    struct DecodedInstruction decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, decoded);

    // ADDIU
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, decoded);

    // ADD
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, decoded);

    // Changing-$zero test
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);
    cpu_execute_instruction(&cpu, decoded);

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

    cpu_execute_instruction(&cpu, decoded);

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

    cpu_execute_instruction(&cpu, decoded);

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

    cpu_execute_instruction(&cpu, decoded);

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
    cpu_execute_instruction(&cpu, decoded);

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
    cpu_execute_instruction(&cpu, decoded);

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
    cpu_execute_instruction(&cpu, decoded);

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
    cpu_execute_instruction(&cpu, decoded);

    assert(cpu.exception_occurred == false);
    assert(cpu.registers[10] == 0x000000007FFFFFFFULL);

    // AND test
    cpu.registers[8] = 0xF0F0;
    cpu.registers[9] = 0x0FF0;

    memory_write32(&bus.memory, 44, 0x01095024);

    cpu.pc = 44;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, decoded);

    assert(cpu.registers[10] == 0x00F0);

    // OR test
    cpu.registers[8] = 0xFF00;
    cpu.registers[9] = 0xF0F0;

    memory_write32(&bus.memory, 48, 0x01095025);

    cpu.pc = 48;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, decoded);

    assert(cpu.registers[10] == 0xFFF0);

    // XOR test
    cpu.registers[8] = 0xFF00;
    cpu.registers[9] = 0xF0F0;

    memory_write32(&bus.memory, 52, 0x01095026);

    cpu.pc = 52;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, decoded);

    assert(cpu.registers[10] == 0x0FF0);

    // NOR test
    cpu.registers[8] = 0xFF00;
    cpu.registers[9] = 0xF0F0;

    memory_write32(&bus.memory, 56, 0x01095027);

    cpu.pc = 56;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, decoded);

    assert(cpu.registers[10] == 0xFFFFFFFFFFFF000FULL);

    // ANDI test
    cpu.registers[8] = 0xF0F0;

    memory_write32(&bus.memory, 60, 0x310A0FF0);

    cpu.pc = 60;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, decoded);

    assert(cpu.registers[10] == 0x00000000000000F0);

    // ORI test
    cpu.registers[8] = 0xF0F0;

    memory_write32(&bus.memory, 64, 0x350A0FF0);

    cpu.pc = 64;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, decoded);

    assert(cpu.registers[10] == 0x000000000000FFF0);

    // XORI test
    cpu.registers[8] = 0xFF00;

    memory_write32(&bus.memory, 68, 0x390A0FF0);

    cpu.pc = 68;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, decoded);

    assert(cpu.registers[10] == 0x000000000000F0F0);

    // LUI test #1
    memory_write32(&bus.memory, 72, 0x3C081234);

    cpu.pc = 72;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, decoded);

    assert(cpu.registers[8] == 0x0000000012340000ULL);

    // LUI test #2
    memory_write32(&bus.memory, 76, 0x3C08F234);

    cpu.pc = 76;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, decoded);

    assert(cpu.registers[8] == 0xFFFFFFFFF2340000ULL);

    // SLT negative number test
    cpu.registers[8] = -5;
    cpu.registers[9] = 10;

    memory_write32(&bus.memory, 80, 0x0109502A);

    cpu.pc = 80;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, decoded);

    assert(cpu.registers[10] == 1);

    // SLT negative number test
    cpu.registers[8] = 5;
    cpu.registers[9] = 10;

    memory_write32(&bus.memory, 84, 0x0109502B);

    cpu.pc = 84;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, decoded);

    assert(cpu.registers[10] == 1);

    // SLL test
    cpu.registers[8] = 5;

    memory_write32(&bus.memory, 88, 0x00084900);

    cpu.pc = 88;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, decoded);

    assert(cpu.registers[9] == 0x0000000000000050);

    // SRL test
    cpu.registers[8] = 0x80000000;

    memory_write32(&bus.memory, 92, 0x00084902);

    cpu.pc = 92;
    instruction = cpu_fetch_instruction(&cpu, &bus);
    decoded = cpu_decode_instruction(instruction);

    cpu_execute_instruction(&cpu, decoded);

    assert(cpu.registers[9] == 0x0000000008000000ULL);

    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL initialization failed: %s\n", SDL_GetError());
        return 1;
    }

    // Create application window
    SDL_Window *window = SDL_CreateWindow(
        "N³ Emulator",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        640,
        480,
        SDL_WINDOW_SHOWN
    );

    if (window == NULL) {
        printf("Window creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    // Main application loop
    int running = 1;
    SDL_Event event;

    while (running) {

        while (SDL_PollEvent(&event)) {

            if (event.type == SDL_QUIT) {
                running = 0;
            }

        }

        SDL_Delay(16);
    }

    // Clean up
    SDL_DestroyWindow(window);
    SDL_Quit();

    bus_destroy(&bus);

    return 0;
}