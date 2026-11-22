// trace.cpp: one trace line per retired instruction (foundation plan, step 6). Owner: Member C.
//
// Line format (handout section 7, matches refiss):
//   <pc> <encoding> <changes> NZCV=<flags>
// - Changed registers in the order r0..r12, sp, lr.
// - Then memory writes in address order, as [addr]=value.
// - A faulting instruction gets no line (fault() exits before step() calls trace_step).
#include "trace.h"
#include "cpu.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

static FILE* trace_file = nullptr;  // stays null without --trace: then trace_step does nothing
static bool tracing = true;         // switched by TRACE_ON / TRACE_OFF

static const char* const NAMES[15] = {
    "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7",
    "r8", "r9", "r10", "r11", "r12", "sp", "lr"
};

void trace_open(const char* path) {
    trace_file = fopen(path, "w");
    if (!trace_file) {
        perror(path);   // e.g. "out/t.txt: No such file or directory"
        exit(2);        // a bad command line, like the other option errors
    }
}

void trace_enable(bool on) {
    tracing = on;
}

// step() calls this after the SVC ran, so TRACE_ON gets its own line and TRACE_OFF doesn't
void trace_step(uint32_t pc, uint16_t h, uint16_t h2, int size, const uint32_t before[16]) {
    if (!trace_file || !tracing) return;

    // pc and the encoding: 4 hex digits, or 8 for a 32-bit instruction (BL)
    if (size == 4) fprintf(trace_file, "%08x %04x%04x", (unsigned)pc, h, h2);
    else           fprintf(trace_file, "%08x %04x", (unsigned)pc, h);

    // registers that changed, r0..r12, sp, lr (pc is never listed)
    for (int i = 0; i < 15; i++) {
        if (cpu.r[i] != before[i]) fprintf(trace_file, " %s=%08x", NAMES[i], (unsigned)cpu.r[i]);
    }

    // this instruction's stores, lowest address first; 2, 4 or 8 hex digits by size
    stable_sort(instruction_writes.begin(), instruction_writes.end(),
                [](const MemWrite& a, const MemWrite& b) { return a.addr < b.addr; });
    for (const MemWrite& w : instruction_writes) {
        fprintf(trace_file, " [%08x]=%0*x", (unsigned)w.addr, w.size * 2, (unsigned)w.val);
    }

    fprintf(trace_file, " NZCV=%d%d%d%d\n", cpu.n, cpu.z, cpu.c, cpu.v);
}
