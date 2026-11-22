// alu.h - ALU helpers, named after the ARMv6-M manual's pseudocode (DDI0419)

#ifndef ALU_H
#define ALU_H

#include <cstdint>
#include "cpu.h"
#include "decoder.h"

struct AddResult {
    uint32_t result;
    bool carry;      // for subtraction, 1 means no borrow
    bool overflow;
};

// A2-34. SUB/CMP use NOT(y) with carry_in = 1, SBC uses NOT(y) with carry_in = C
AddResult AddWithCarry(uint32_t x, uint32_t y, bool carry_in);

void set_nz(Cpu& c, uint32_t result);
uint32_t read_reg(const Cpu& c, int n);   // r15 reads as address + 4

struct ShiftResult {
    uint32_t result;
    bool carry;
};

// shift by 0 returns x and carry_in unchanged
ShiftResult LSL_C(uint32_t x, uint32_t amount, bool carry_in);
ShiftResult LSR_C(uint32_t x, uint32_t amount, bool carry_in);
ShiftResult ASR_C(uint32_t x, uint32_t amount, bool carry_in);
ShiftResult ROR_C(uint32_t x, uint32_t amount, bool carry_in);

// is B<cond> taken? (A6-93)
bool ConditionPassed(const Cpu& c, int cond);

bool exec_branch(Cpu& c, const Inst& in);   // branches.cpp

#endif
