#ifndef CPU_H
#define CPU_H
#include <cstdint>

struct Cpu {
    uint32_t r[16];
    bool branched;
    int N, Z, C, V;
    uint64_t instret;

};

extern Cpu Core;
#endif
