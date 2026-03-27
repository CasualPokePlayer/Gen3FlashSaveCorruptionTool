cmake_minimum_required(VERSION 3.13)

list(APPEND CMAKE_MODULE_PATH $ENV{DEVKITPRO}/cmake)
list(APPEND CMAKE_MODULE_PATH $ENV{DEVKITPRO}/cmake/Platform)
set(DKP_GBA_PLATFORM_LIBRARY libgba)

include(GBA)
include(NintendoGBA)

project(FlashSaveCorruptionTool LANGUAGES C ASM)

set(CMAKE_C_STANDARD 11)

add_executable(EmeraldSaveCorruptionToolMB main.c)
add_executable(EmeraldSaveCorruptionToolROM main.c)
target_compile_definitions(EmeraldSaveCorruptionToolMB PRIVATE INCLUDE_EMERALD_SAVE)
target_compile_definitions(EmeraldSaveCorruptionToolROM PRIVATE INCLUDE_EMERALD_SAVE)
gba_create_rom(EmeraldSaveCorruptionToolMB MULTIBOOT PAD)
# BPEE is Emerald's game code, use it for emu autodetection
gba_create_rom(EmeraldSaveCorruptionToolROM PAD GAMECODE BPEE)

add_executable(RubySapphireSaveCorruptionToolMB main.c)
add_executable(RubySapphireSaveCorruptionToolROM main.c)
target_compile_definitions(RubySapphireSaveCorruptionToolMB PRIVATE INCLUDE_SAPPHIRE_SAVE)
target_compile_definitions(RubySapphireSaveCorruptionToolROM PRIVATE INCLUDE_SAPPHIRE_SAVE)
gba_create_rom(RubySapphireSaveCorruptionToolMB MULTIBOOT PAD)
# AXPE is Sapphire's game code, use it for emu autodetection
gba_create_rom(RubySapphireSaveCorruptionToolROM PAD GAMECODE AXPE)

add_executable(FireRedSaveCorruptionToolMB main.c)
add_executable(FireRedSaveCorruptionToolROM main.c)
target_compile_definitions(FireRedSaveCorruptionToolMB PRIVATE INCLUDE_FIRERED_SAVE)
target_compile_definitions(FireRedSaveCorruptionToolROM PRIVATE INCLUDE_FIRERED_SAVE)
gba_create_rom(FireRedSaveCorruptionToolMB MULTIBOOT PAD)
# BPRE is FireRed's game code, use it for emu autodetection
gba_create_rom(FireRedSaveCorruptionToolROM PAD GAMECODE BPRE)
