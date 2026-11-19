#pragma once
#include <cstdint>


//Memory Map
constexpr uint32_t ROM_BASE = 0x00000000u;
constexpr uint32_t ROM_SIZE = 0x00100000u;
constexpr uint32_t RAM_BASE = 0x20000000u;
constexpr uint32_t RAM_SIZE = 0x00040000u;


enum class MemFaultType { UNALIGNED, BUS};

struct MemFault{
    MemFaultType type;
    uint32_t addr;

};

const char* mem_fault_name(MemFaultType t);


uint32_t read32(uint32_t addr);
void     write32(uint32_t addr, uint32_t value);
uint16_t peek16(uint32_t addr);

uint16_t fetch16(uint32_t pc);
bool load_byte(uint32_t addr, uint8_t value);
void mem_reset();
