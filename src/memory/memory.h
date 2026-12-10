#ifndef MEMORY_H
#define MEMORY_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define MEMORY_RAM_SIZE (4 * 1024 * 1024)

struct Memory {
    uint8_t *ram;
    size_t ram_size;
};

bool memory_init(struct Memory *memory);
void memory_destroy(struct Memory *memory);

uint8_t memory_read8(struct Memory *memory, uint32_t address);
void memory_write8(struct Memory *memory, uint32_t address, uint8_t value);

uint16_t memory_read16(struct Memory *memory, uint32_t address);
void memory_write16(struct Memory *memory, uint32_t address, uint16_t value);

uint32_t memory_read32(struct Memory *memory, uint32_t address);
void memory_write32(struct Memory *memory, uint32_t address, uint32_t value);

uint64_t memory_read64(struct Memory *memory, uint32_t address);
void memory_write64(struct Memory *memory, uint32_t address, uint64_t value);

#endif