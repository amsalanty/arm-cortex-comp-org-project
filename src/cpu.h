#ifndef CPU_H
#define CPU_H

#include <cstdint>
#include <vector>
using namespace std;

// shared state and memory interface: member C owns these, my code only calls them
struct Cpu {
    uint32_t r[16];  // r[15] = address of the instruction being executed
    bool n, z, c, v;
    bool branched;   // set when an instruction writes pc, so the loop doesn't add the size
};

uint16_t peek16(uint32_t addr);  // raw read with no fault checks, for --disasm

// these raise UNALIGNED / BUS themselves
uint32_t read32(uint32_t addr);
uint32_t read16(uint32_t addr);
uint32_t read8(uint32_t addr);
void write32(uint32_t addr, uint32_t v);
void write16(uint32_t addr, uint32_t v);
void write8(uint32_t addr, uint32_t v);

[[noreturn]] void fault(const char* type);  // prints FAULT <type> at pc=... and exits 255

struct MemWrite {
    uint32_t addr;
    int size;
    uint32_t val;
};
extern vector<MemWrite> writes;  // stores add to this, the trace prints it sorted and clears it

#endif
