#include "cpu.h"
#include "decoder.h"
#include "svc.h"
#include "trace.h"
#include <cstdlib>

Cpu cpu;  // as a global it starts all-zero
extern bool opt_m0plus;            // set by --cpu in main.cpp
int mem_cycles(const Inst& in);    // Ammar's (memops.cpp); remove once decoder.h declares it

void reset() {
    cpu.r[13] = read32(0x00000000) & ~3u;   // sp takes word 0, bits 1:0 cleared (word-aligned)

    cpu.r[15] = read32(0x00000004);     // pc takes word 1, bit 0 must be 1 (Thumb)
    fault_pc = cpu.r[15];      // stored so an INVSTATE fault reports it unchanged
    
    if (!(cpu.r[15] & 1)) fault("INVSTATE");
    cpu.r[15] &= ~1u;          // pc = the real instruction address

    cpu.r[14] = 0xFFFFFFFFu;      // lr = 0xFFFFFFFF

    for (int i = 0; i < 13; i++) {       // zero all r0-r12
        cpu.r[i] = 0;
    }
    cpu.n = cpu.z = cpu.c = cpu.v = false;  // all flags clear
    cpu.branched = false;         // branched & instret initially none
    cpu.instret = 0;
    cpu.cycles = 0;
}

// One instruction: fetch, decode, execute, advance pc, retire, trace.
void step() {
    uint32_t pc = cpu.r[15];
    fault_pc = pc;    // current instruction for faults in case cpu.r[15] was changed
    
    uint32_t registers_before[16];          // original value of registers so the trace can show changes
    for (int i = 0; i < 16; i++) {
        registers_before[i] = cpu.r[i];
    }

    instruction_writes.clear();      // only this instruction's stores for tracing


/*********************************************************************************************************
** FETCH 
**********************************************************************************************************/
    uint16_t h = read16(pc);
    uint16_t h2 = 0;
    if (is32(h)) {
        fault_pc = pc + 2;   // if the second halfword faults, report its address
        h2 = read16(pc + 2);      // get second helfword if instruction is BL (32-bit)
        fault_pc = pc;   // restore the fault_pc to the first halfword for the rest of the instruction
    }

/*********************************************************************************************************
** DECODE 
**********************************************************************************************************/
    Inst in = decode(pc, h, h2);

/*********************************************************************************************************
** EXECUTE 
**********************************************************************************************************/
    int exit_status = -1;     // set by SVC EXIT

    if (in.op == UNDEF) fault("UNDEFINED");
    else if (in.op == SVC) exit_status = svc(in.imm);
    else if (in.op == NOP) { }
    else if (!exec_mem(cpu, in) && !exec_alu_branch(cpu, in)) fault("UNDEFINED");

    // cycles: after execute (branched is only known now), before branched is cleared below.
    // a faulting instruction never gets here
    if (in.op == SVC) {
        cpu.cycles += 1;                          // services cost 1, whatever they touch
    } else {
        cpu.cycles += 1 + mem_cycles(in);         // + one per data load/store
        if (cpu.branched) cpu.cycles += opt_m0plus ? 1 : 2;   // pipeline refill
        if (in.size == 4) cpu.cycles += 1;        // BL, the only 32-bit instruction
    }

    if (!cpu.branched) cpu.r[15] = pc + in.size;  // branches set pc themselves
    cpu.branched = false;

    cpu.instret++;          // it retired: count it, then trace it
    trace_step(pc, h, h2, in.size, registers_before);

    if (exit_status >= 0) exit(exit_status);
}
