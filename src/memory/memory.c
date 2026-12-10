#include <stdlib.h>
#include "memory.h"

static bool memory_range_valid(struct Memory *memory, uint32_t address, size_t size) {
    
    if (memory == NULL || memory->ram == NULL) {
        return false;
    }

    if (address > memory->ram_size) {
        return false;
    }

    return size <= memory->ram_size - address;
}

bool memory_init(struct Memory *memory) {

    if (memory == NULL) {
        return false;
    }

    memory->ram = calloc(MEMORY_RAM_SIZE, sizeof(uint8_t));

    if (memory->ram == NULL) {
        return false;
    }

    memory->ram_size = MEMORY_RAM_SIZE;
    return true;
}

void memory_destroy(struct Memory *memory) {

    if (memory == NULL) {
        return;
    }

    free(memory->ram);
    memory->ram = NULL;
    memory->ram_size = 0;
}

uint8_t memory_read8(struct Memory *memory, uint32_t address) {

    if (!memory_range_valid(memory, address, 1)) {
        return 0;
    }

    return memory->ram[address];
}

void memory_write8(struct Memory *memory, uint32_t address, uint8_t value) {
    
    if (!memory_range_valid(memory, address, 1)) {
        return;
    }

    memory->ram[address] = value;
}

uint16_t memory_read16(struct Memory *memory, uint32_t address) {
    
    if (address % 2 != 0 || !memory_range_valid(memory, address, 2)) {
        return 0;
    }

    uint16_t result = (memory_read8(memory, address) << 8) | memory_read8(memory, address + 1);
    return result;
}

void memory_write16(struct Memory *memory, uint32_t address, uint16_t value) {
    
    if (address % 2 != 0 || !memory_range_valid(memory, address, 2)) {
        return;
    }

    uint8_t first_byte = (value >> 8) & 0xFF;
    uint8_t sec_byte = value & 0xFF;

    memory_write8(memory, address, first_byte);
    memory_write8(memory, address + 1, sec_byte);
}

uint32_t memory_read32(struct Memory *memory, uint32_t address) {

    if (address % 4 != 0 || !memory_range_valid(memory, address, 4)) {
        return 0;
    }

    uint32_t result = ((uint32_t)memory_read16(memory, address) << 16) | memory_read16(memory, address + 2);
    return result;
}

void memory_write32(struct Memory *memory, uint32_t address, uint32_t value) {

    if (address % 4 != 0 || !memory_range_valid(memory, address, 4)) {
        return;
    }

    uint16_t first_16 = (value >> 16) & 0xFFFF;
    uint16_t sec_16 = value & 0xFFFF;

    memory_write16(memory, address, first_16);
    memory_write16(memory, address + 2, sec_16);
}

uint64_t memory_read64(struct Memory *memory, uint32_t address) {

    if (address % 8 != 0 || !memory_range_valid(memory, address, 8)) {
        return 0;
    }

    uint64_t result = ((uint64_t)memory_read32(memory, address) << 32) | memory_read32(memory, address + 4);
    return result;
}

void memory_write64(struct Memory *memory, uint32_t address, uint64_t value) {

    if (address % 8 != 0 || !memory_range_valid(memory, address, 8)) {
        return;
    }

    uint32_t first_32 = (value >> 32) & 0xFFFFFFFF;
    uint32_t sec_32 = value & 0xFFFFFFFF;

    memory_write32(memory, address, first_32);
    memory_write32(memory, address + 4, sec_32);
}