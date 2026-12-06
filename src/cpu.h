#ifndef CPU_H
#define CPU_H

#include <cstdint>
#include <vector>
#include "memory.h"  // read32/16/8, write32/16/8, peek16
#include "fault.h"   // fault()
using namespace std;

// shared state and memory interface: member C owns these, my code only calls them
struct Cpu {
    uint32_t r[16];  // r[15] = address of the instruction being executed
    bool n, z, c, v;
    bool branched;   // set when an instruction writes pc, so the loop doesn't add the size
    uint64_t instret; // instructions retired, for --max-instr
    uint64_t cycles;  // clock cycles so far, for SVC CYCLES (64 bits: can pass 2^32)
};

extern Cpu cpu;

struct MemWrite {
    uint32_t addr;
    int size;
    uint32_t val;
};
extern vector<MemWrite> instruction_writes;  // stores add to this; step() clears it before each instruction, the trace prints it sorted

void reset();  // power-on state from the vector table; call after load_program()
void step();   // runs one instruction: fetch, decode, execute, advance pc, retire, trace

#endif
