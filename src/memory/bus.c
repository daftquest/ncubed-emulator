#include "bus.h"

bool bus_init(struct Bus *bus) {
    
    if (bus == NULL) {
        return false;
    }

    bus->cartridge.rom = NULL;
    bus->cartridge.rom_size = 0;

    return memory_init(&bus->memory);
}

void bus_destroy(struct Bus *bus) {
    
    if (bus == NULL) {
        return;
    }

    cartridge_destroy(&bus->cartridge);
    memory_destroy(&bus->memory);
}

static uint32_t bus_translate_address(uint32_t address) {

    if ((address >= 0x80000000 && address <= 0x9FFFFFFF) ||
        (address >= 0xA0000000 && address <= 0xBFFFFFFF)) {
        return address & 0x1FFFFFFF;
    }

    return address;
}

uint8_t bus_read8(struct Bus *bus, uint32_t address) {

    if (bus == NULL) {
        return 0;
    }

    uint32_t physical_address = bus_translate_address(address);

    if (physical_address >= CARTRIDGE_BASE_ADDRESS) {
        
        uint32_t offset = physical_address - CARTRIDGE_BASE_ADDRESS;

        if (offset < bus->cartridge.rom_size) {
            return bus->cartridge.rom[offset];
        }

        return 0;
    }

    if (physical_address >= bus->memory.ram_size) {
        return 0;
    }

    return memory_read8(&bus->memory, physical_address);
}

void bus_write8(struct Bus *bus, uint32_t address, uint8_t value) {

    if (bus == NULL) {
        return;
    }

    uint32_t physical_address = bus_translate_address(address);

    if (physical_address >= bus->memory.ram_size) {
        return;
    }

    memory_write8(&bus->memory, physical_address, value);
}

uint16_t bus_read16(struct Bus *bus, uint32_t address) {

    if (address % 2 != 0 || bus == NULL) {
        return 0;
    }

    uint32_t physical_address = bus_translate_address(address);

    if (physical_address >= CARTRIDGE_BASE_ADDRESS) {
        
        uint32_t offset = physical_address - CARTRIDGE_BASE_ADDRESS;

        if (offset <= bus->cartridge.rom_size && bus->cartridge.rom_size - offset >= 2) {
            return ((uint16_t)bus->cartridge.rom[offset] << 8) | bus->cartridge.rom[offset + 1];
        }

        return 0;
    }

    if (physical_address >= bus->memory.ram_size) {
        return 0;
    }

    return memory_read16(&bus->memory, physical_address);
}

void bus_write16(struct Bus *bus, uint32_t address, uint16_t value) {

    if (address % 2 != 0 || bus == NULL) {
        return;
    }

    uint32_t physical_address = bus_translate_address(address);

    if (physical_address >= bus->memory.ram_size ||
        bus->memory.ram_size - physical_address < 2) {
        return;
    }

    memory_write16(&bus->memory, physical_address, value);
}

uint32_t bus_read32(struct Bus *bus, uint32_t address) {

    if (address % 4 != 0 || bus == NULL) {
        return 0;
    }

    uint32_t physical_address = bus_translate_address(address);

    if (physical_address >= CARTRIDGE_BASE_ADDRESS) {
        
        uint32_t offset = physical_address - CARTRIDGE_BASE_ADDRESS;

        if (offset <= bus->cartridge.rom_size && bus->cartridge.rom_size - offset >= 4) {
            return ((uint32_t)bus->cartridge.rom[offset] << 24) |
                    ((uint32_t)bus->cartridge.rom[offset + 1] << 16) |
                    ((uint32_t)bus->cartridge.rom[offset + 2] << 8) |
                    bus->cartridge.rom[offset + 3];
        }

        return 0;
    }

    if (physical_address >= bus->memory.ram_size) {
        return 0;
    }

    return memory_read32(&bus->memory, physical_address);
}

void bus_write32(struct Bus *bus, uint32_t address, uint32_t value) {

    if (address % 4 != 0 || bus == NULL) {
        return;
    }

    uint32_t physical_address = bus_translate_address(address);

    if (physical_address >= bus->memory.ram_size ||
        bus->memory.ram_size - physical_address < 4) {
        return;
    }

    memory_write32(&bus->memory, physical_address, value);
}

uint64_t bus_read64(struct Bus *bus, uint32_t address) {

    if (address % 8 != 0 || bus == NULL) {
        return 0;
    }

    uint32_t physical_address = bus_translate_address(address);

    if (physical_address >= CARTRIDGE_BASE_ADDRESS) {
        
        uint32_t offset = physical_address - CARTRIDGE_BASE_ADDRESS;

        if (offset <= bus->cartridge.rom_size && bus->cartridge.rom_size - offset >= 8) {
            return ((uint64_t)bus->cartridge.rom[offset] << 56) |
                    ((uint64_t)bus->cartridge.rom[offset + 1] << 48) |
                    ((uint64_t)bus->cartridge.rom[offset + 2] << 40) |
                    ((uint64_t)bus->cartridge.rom[offset + 3] << 32) |
                    ((uint64_t)bus->cartridge.rom[offset + 4] << 24) |
                    ((uint64_t)bus->cartridge.rom[offset + 5] << 16) |
                    ((uint64_t)bus->cartridge.rom[offset + 6] << 8) |
                    bus->cartridge.rom[offset + 7];
        }

        return 0;
    }

    if (physical_address >= bus->memory.ram_size || bus->memory.ram_size - physical_address < 8) {
        return 0;
    }

    return memory_read64(&bus->memory, physical_address);
}

void bus_write64(struct Bus *bus, uint32_t address, uint64_t value) {

    if (address % 8 != 0 || bus == NULL) {
        return;
    }

    uint32_t physical_address = bus_translate_address(address);

    if (physical_address >= bus->memory.ram_size ||
        bus->memory.ram_size - physical_address < 8) {
        return;
    }

    memory_write64(&bus->memory, physical_address, value);
}