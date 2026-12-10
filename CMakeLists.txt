cmake_minimum_required(VERSION 3.16)

project(N³Emulator C)

# Use C17
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Find SDL2
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)

# Collect source files
add_executable(n64
    src/main.c
    src/cpu/cpu.c
    src/memory/memory.c
    src/memory/bus.c
    src/cartridge/cartridge.c
)

# Link SDL2
target_link_libraries(n64 PRIVATE PkgConfig::SDL2)

# Enable compiler warnings
target_compile_options(n64 PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)