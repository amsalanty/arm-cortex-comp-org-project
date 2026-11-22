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

Cpu cpu;  // as a global it starts all-zero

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
    uint16_t h = fetch16(pc);
    uint16_t h2 = 0;
    if (is32(h)) {
        fault_pc = pc + 2;   // if the second halfword faults, report its address
        h2 = fetch16(pc + 2);      // get second helfword if instruction is BL (32-bit)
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

    if (!cpu.branched) cpu.r[15] = pc + in.size;  // branches set pc themselves
    cpu.branched = false;

    cpu.instret++;          // it retired: count it, then trace it
    trace_step(pc, h, h2, in.size, registers_before);

    if (exit_status >= 0) exit(exit_status);
}
