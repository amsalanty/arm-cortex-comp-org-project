// fault.cpp: the one fault handler everyone calls (foundation plan, shared piece 5).
// Owner: Member C.
#include "fault.h"
#include <cstdio>
#include <cstdlib>

uint32_t fault_pc = 0;

void fault(const char* type) {
    fflush(stdout);
    fprintf(stderr, "FAULT %s at pc=0x%08x\n", type, (unsigned)fault_pc);
    exit(255);
}