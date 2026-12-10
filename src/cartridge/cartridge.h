#ifndef CARTRIDGE_H
#define CARTRIDGE_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

struct Cartridge {
    uint8_t *rom;
    size_t rom_size;
};

bool cartridge_load(struct Cartridge *cartridge, const char *filename);
void cartridge_destroy(struct Cartridge *cartridge);

#endif