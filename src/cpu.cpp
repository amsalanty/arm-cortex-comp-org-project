// cpu.cpp: reset and the fetch-decode-execute loop (foundation plan, step 4). Owner: Member C.
//
// Belongs here:
// - Reset: sp = word at address 0 with bits 1:0 cleared; pc = word at address 4, whose bit 0
//   must be 1 and is then cleared; lr = 0xFFFFFFFF; every other register 0.
// - The loop: fetch the halfword at pc (two halfwords for BL), decode it, hand it to the
//   executors (Member A's exec_mem, Member B's ALU and branches, the SVC handler), apply the
//   agreed pc rule, write the trace line, count the instruction.
// - The instruction limit from --max-instr: print LIMIT at pc=... and exit 254.
// - Catching a fault: print FAULT <type> at pc=0x%08x to stderr and exit 255.
//   The faulting instruction does not retire and gets no trace line.



#include "cpu.h"
#include "decoder.h"
#include "svc.h"
#include "trace.h"
#include <cstdlib>

Cpu cpu;  // the one definition of the extern in cpu.h; as a global it starts all-zero

// Power-on state, from the vector table the loader put at the start of ROM.
void reset() 
{
    cpu.r[13] = read32(0x00000000) & ~3u;   // 1. sp: word 0, bits 1:0 cleared (sp is word-aligned)

    uint32_t vector = read32(0x00000004);   // 2. reset vector: where execution starts
    fault_pc = vector;                      // 3. stored raw, so an INVSTATE fault reports it unchanged
    cpu.r[15] = vector;
    if (!(vector & 1)) fault("INVSTATE");   // 4. bit 0 must be 1: the M0 only runs Thumb code
    cpu.r[15] = vector & ~1u;               // 5. the real instruction address

    cpu.r[14] = 0xFFFFFFFFu;                // 6. lr

    for (int i = 0; i < 13; i++) {          // 7. r0-r12, the flags, branched, instret
        cpu.r[i] = 0;
    }
    cpu.n = cpu.z = cpu.c = cpu.v = false;
    cpu.branched = false;
    cpu.instret = 0;

}

// One instruction: fetch, decode, execute, advance pc, retire, trace.
void step() {
    uint32_t pc = cpu.r[15];
    fault_pc = pc;                          // any fault from here on reports this instruction

    uint16_t h = fetch16(pc);
    uint16_t h2 = 0;
    if (is32(h)) h2 = fetch16(pc + 2);      // 32-bit (BL): its second halfword

    Inst in = decode(pc, h, h2);

    uint32_t before[16];                    // registers before, so the trace can show changes
    for (int i = 0; i < 16; i++) {
        before[i] = cpu.r[i];
    }
    writes.clear();                         // only this instruction's stores
    int exit_status = -1;                   // set by SVC EXIT

    if (in.op == UNDEF) fault("UNDEFINED");
    else if (in.op == SVC) exit_status = svc(in.imm);
    else if (in.op == NOP) { }
    else if (!exec_mem(cpu, in) && !exec_alu_branch(cpu, in)) fault("UNDEFINED");

    if (!cpu.branched) cpu.r[15] = pc + in.size;  // branches set pc themselves
    cpu.branched = false;

    cpu.instret++;                          // it retired: count it, then trace it
    trace_step(pc, h, h2, in.size, before);

    if (exit_status >= 0) exit(exit_status);
}
