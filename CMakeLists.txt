cmake_minimum_required(VERSION 3.13)

list(APPEND CMAKE_MODULE_PATH $ENV{DEVKITPRO}/cmake)
list(APPEND CMAKE_MODULE_PATH $ENV{DEVKITPRO}/cmake/Platform)
set(DKP_GBA_PLATFORM_LIBRARY libgba)

include(GBA)
include(NintendoGBA)

project(FlashSaveCorruptionTool LANGUAGES C ASM)

set(CMAKE_C_STANDARD 11)

add_executable(FlashSaveCorruptionToolMB main.c)
add_executable(FlashSaveCorruptionToolROM main.c)
gba_create_rom(FlashSaveCorruptionToolMB MULTIBOOT PAD)
# BPEE is Emerald's game code, use it for emu autodetection
gba_create_rom(FlashSaveCorruptionToolROM PAD GAMECODE BPEE)
