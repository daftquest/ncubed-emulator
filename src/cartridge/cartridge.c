#include <stdio.h>
#include <stdlib.h>

#include "cartridge.h"

bool cartridge_load(struct Cartridge *cartridge, const char *filename) {

    if (cartridge == NULL || filename == NULL) {
        return false;
    }
    
    FILE *file = fopen(filename, "rb");

    if (file == NULL) {
        return false;
    }

    // Move to the end of the file to determine the size.
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return false;
    }

    long file_size = ftell(file);
    if (file_size <= 0) {
        fclose(file);
        return false;
    }

    // Then move the file-pointer back to the beginning.
    rewind(file);

    cartridge->rom = malloc(file_size);

    if (cartridge->rom == NULL) {
        fclose(file);
        return false;
    }

    size_t bytes_read = fread(cartridge->rom, 1, file_size, file);

    if (bytes_read != (size_t)file_size) {
        free(cartridge->rom);
        cartridge->rom = NULL;
        fclose(file);
        return false;
    }

    cartridge->rom_size = (size_t)file_size;
    fclose(file);
    return true;
}

void cartridge_destroy(struct Cartridge *cartridge) {
    if (cartridge == NULL) {
        return;
    }

    free(cartridge->rom);
    cartridge->rom = NULL;
    cartridge->rom_size = 0;
}