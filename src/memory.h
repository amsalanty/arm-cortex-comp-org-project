#pragma once
#include <cstdint>


//Memory Map
constexpr uint32_t ROM_BASE = 0x00000000u;
constexpr uint32_t ROM_SIZE = 0x00100000u;
constexpr uint32_t RAM_BASE = 0x20000000u;
constexpr uint32_t RAM_SIZE = 0x00040000u;


// these raise UNALIGNED / BUS themselves through fault() (fault.h)
uint8_t  read8(uint32_t addr);
uint16_t read16(uint32_t addr);
uint32_t read32(uint32_t addr);
void     write32(uint32_t addr, uint32_t v);
void     write16(uint32_t addr, uint32_t v);
void     write8(uint32_t addr, uint32_t v);

uint16_t fetch16(uint32_t pc);   // instruction fetch, with fault checks
uint16_t peek16(uint32_t addr);  // raw read with no fault checks, for --disasm

bool load_byte(uint32_t addr, uint8_t value);  // false if addr is outside ROM/RAM (loader exits 253)
void mem_reset();
