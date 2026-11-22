// alu.h: shared ALU helpers (foundation plan: "named after the ARM manual's pseudocode,
// owned by B"). Owner: Member B.
//
// Belongs here (declarations only):
// - AddWithCarry(x, y, carry_in) -> result, carry_out, overflow   (DDI0419 A2.2.1, A2-31 to A2-34)
//   ADD/ADC use y and carry_in as given; SUB/CMP/SBC/RSB use NOT(y), with carry_in = 1 for
//   SUB/CMP/RSB and = C for SBC. Carry out of a subtraction means "no borrow".
// - Shift helpers that also return the carry out: LSL, LSR, ASR, ROR, with the amount 0,
//   1-31, 32 and over-32 cases handled explicitly (x << 32 is undefined behaviour in C++).
// - A condition check for B<cond>: given the 4-bit cond and N Z C V, is it taken? (A6.3, A6-93)
//
// Rules: uint32_t everywhere; cast to int32_t only where a signed meaning is needed.

#ifndef ALU_H
#define ALU_H

#include <cstdint>
#include "cpu.h"
#include "decoder.h"

// ---- AddWithCarry (A2-31) ----

struct AddResult {
    uint32_t result;
    bool carry;      // carry out of bit 31 (for a subtraction: 1 = no borrow)
    bool overflow;   // the signed result did not fit in 32 bits
};

AddResult AddWithCarry(uint32_t x, uint32_t y, bool carry_in);

// ---- flags and registers ----

void set_nz(Cpu& c, uint32_t result);   // N = bit 31, Z = (result == 0); C and V unchanged

uint32_t read_reg(const Cpu& c, int n); // r0-r14 as stored; r15 (pc) reads as address + 4

// ---- shifts with carry out (A2-32, A2-33) ----
// amount 0 returns x and carry_in unchanged, so register shifts by 0 leave C alone.
// Amounts 32 and over are handled without ever doing x << 32 or x >> 32.

struct ShiftResult {
    uint32_t result;
    bool carry;
};

ShiftResult LSL_C(uint32_t x, uint32_t amount, bool carry_in);
ShiftResult LSR_C(uint32_t x, uint32_t amount, bool carry_in);
ShiftResult ASR_C(uint32_t x, uint32_t amount, bool carry_in);
ShiftResult ROR_C(uint32_t x, uint32_t amount, bool carry_in);

// ---- the two halves of exec_alu_branch ----
// exec_alu_branch (decoder.h) is in alu.cpp; its default: hands the op to exec_branch.

bool exec_branch(Cpu& c, const Inst& in);   // branches.cpp; false if not a branch op

#endif
