// cpu.h: CPU state (foundation plan, shared piece 2 and piece 3). Owner: Member C.
//
// Belongs here:
// - The Cpu struct: 16 registers (r0-r12, sp = r13, lr = r14, pc = r15), the N Z C V flags,
//   and the count of instructions retired.
// - How pc changes (piece 3): the agreed field that branches and POP {pc} set instead of
//   writing pc themselves.
//
// Rules from the handout and the plan:
// - While an instruction runs, register 15 holds that instruction's own address.
//   Reading pc as an operand gives address + 4.
// - No zero register, no interrupts, one stack pointer.
// - Use uint32_t for registers; csast to int32_t only for signed comparisons.
#ifndef CPU_H
#define CPU_H

#pragma once 
#include <cstdint>

struct Cpu {
    uint32_t r[15];
    bool branched;
    int N, Z, C, V;
    uint64_t instret;

};

extern Cpu Core;

#endif 