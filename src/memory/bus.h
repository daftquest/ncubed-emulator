#ifndef BUS_H
#define BUS_H

#include <stdbool.h>
#include <stdint.h>

#include "memory.h"
#include "../cartridge/cartridge.h"

#define CARTRIDGE_BASE_ADDRESS 0x10000000

struct Bus {
    struct Memory memory;
    struct Cartridge cartridge;
};

bool bus_init(struct Bus *bus);
void bus_destroy(struct Bus *bus);

uint8_t bus_read8(struct Bus *bus, uint32_t address);
void bus_write8(struct Bus *bus, uint32_t address, uint8_t value);

uint16_t bus_read16(struct Bus *bus, uint32_t address);
void bus_write16(struct Bus *bus, uint32_t address, uint16_t value);

uint32_t bus_read32(struct Bus *bus, uint32_t address);
void bus_write32(struct Bus *bus, uint32_t address, uint32_t value);

uint64_t bus_read64(struct Bus *bus, uint32_t address);
void bus_write64(struct Bus *bus, uint32_t address, uint64_t value);

#endif