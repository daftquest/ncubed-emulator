cmake_minimum_required(VERSION 3.16)

project(N3Emulator C)

# Use C17
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Find SDL2
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)

# Shared emulator source files
set(EMULATOR_SOURCES
    src/cpu/cpu.c
    src/memory/memory.c
    src/memory/bus.c
    src/cartridge/cartridge.c
)

# Main emulator
add_executable(n64
    src/main.c
    ${EMULATOR_SOURCES}
)

target_link_libraries(n64 PRIVATE PkgConfig::SDL2)

# CPU tests
add_executable(test_cpu
    tests/test_cpu.c
    ${EMULATOR_SOURCES}
)

# Enable compiler warnings for both executables
target_compile_options(n64 PRIVATE
    -Wall -Wextra -Wpedantic
)

target_compile_options(test_cpu PRIVATE
    -Wall -Wextra -Wpedantic
)