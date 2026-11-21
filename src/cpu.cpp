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

Cpu cpu;  // the one definition of the extern in cpu.h; as a global it starts all-zero
