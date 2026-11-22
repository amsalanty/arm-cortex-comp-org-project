// alu.cpp - data processing instructions and flags

#include "alu.h"

// add in 64 bits; if cutting back to 32 bits changes the value there was a carry/overflow
AddResult AddWithCarry(uint32_t x, uint32_t y, bool carry_in) {
    uint64_t unsigned_sum = (uint64_t)x + (uint64_t)y + (carry_in ? 1 : 0);
    int64_t signed_sum = (int64_t)(int32_t)x + (int64_t)(int32_t)y + (carry_in ? 1 : 0);
    uint32_t result = (uint32_t)unsigned_sum;

    AddResult r;
    r.result = result;
    r.carry = (uint64_t)result != unsigned_sum;
    r.overflow = (int64_t)(int32_t)result != signed_sum;
    return r;
}

void set_nz(Cpu& c, uint32_t result) {
    c.n = (result >> 31) & 1;
    c.z = (result == 0);
}

uint32_t read_reg(const Cpu& c, int n) {
    if (n == 15) return c.r[15] + 4;   // r[15] is this instruction's address
    return c.r[n];
}

// shifts (A2-32). careful: x << 32 is undefined in C++, so 32+ is handled separately

ShiftResult LSL_C(uint32_t x, uint32_t amount, bool carry_in) {
    if (amount == 0) return {x, carry_in};
    if (amount < 32) return {x << amount, ((x >> (32 - amount)) & 1) != 0};
    if (amount == 32) return {0, (x & 1) != 0};
    return {0, false};
}

ShiftResult LSR_C(uint32_t x, uint32_t amount, bool carry_in) {
    if (amount == 0) return {x, carry_in};
    if (amount < 32) return {x >> amount, ((x >> (amount - 1)) & 1) != 0};
    if (amount == 32) return {0, (x >> 31) != 0};
    return {0, false};
}

ShiftResult ASR_C(uint32_t x, uint32_t amount, bool carry_in) {
    if (amount == 0) return {x, carry_in};
    if (amount < 32) return {(uint32_t)((int32_t)x >> amount), ((x >> (amount - 1)) & 1) != 0};
    bool sign = (x >> 31) != 0;   // 32 or more: every bit becomes the sign bit
    return {sign ? 0xFFFFFFFFu : 0u, sign};
}

ShiftResult ROR_C(uint32_t x, uint32_t amount, bool carry_in) {
    if (amount == 0) return {x, carry_in};
    uint32_t m = amount % 32;
    uint32_t result = (m == 0) ? x : (x >> m) | (x << (32 - m));
    return {result, (result >> 31) != 0};
}

bool ConditionPassed(const Cpu& c, int cond) {
    bool result = false;
    switch ((cond >> 1) & 7) {
    case 0: result = c.z; break;                  // EQ / NE
    case 1: result = c.c; break;                  // CS / CC
    case 2: result = c.n; break;                  // MI / PL
    case 3: result = c.v; break;                  // VS / VC
    case 4: result = c.c && !c.z; break;          // HI / LS
    case 5: result = c.n == c.v; break;           // GE / LT
    case 6: result = c.n == c.v && !c.z; break;   // GT / LE
    case 7: result = true; break;                 // AL
    }
    // odd codes are the opposite of the even one before them (except 1111)
    if ((cond & 1) && cond != 15) result = !result;
    return result;
}

// small wrappers so each case below fits on one line

static uint32_t add_flags(Cpu& c, uint32_t x, uint32_t y, bool carry_in) {
    AddResult a = AddWithCarry(x, y, carry_in);
    set_nz(c, a.result);
    c.c = a.carry;
    c.v = a.overflow;
    return a.result;
}

static uint32_t sub_flags(Cpu& c, uint32_t x, uint32_t y) {
    return add_flags(c, x, ~y, true);   // x - y = x + NOT(y) + 1
}

static uint32_t logic_flags(Cpu& c, uint32_t result) {   // only N and Z
    set_nz(c, result);
    return result;
}

static uint32_t shift_flags(Cpu& c, ShiftResult s) {     // N, Z and C
    set_nz(c, s.result);
    c.c = s.carry;
    return s.result;
}

static void write_reg(Cpu& c, int d, uint32_t v) {
    if (d == 15) {
        c.r[15] = v & ~1u;   // writing pc is a branch
        c.branched = true;
    } else if (d == 13) {
        c.r[13] = v & ~3u;   // sp stays word aligned
    } else {
        c.r[d] = v;
    }
}

// fields come from decode(). for the 010000 group rd = rn = bits 2:0, rm = bits 5:3
bool exec_alu_branch(Cpu& c, const Inst& in) {
    uint32_t* r = c.r;

    switch (in.op) {
    // add / subtract
    case MOV_I:  r[in.rd] = logic_flags(c, in.imm); return true;
    case ADD_I3: r[in.rd] = add_flags(c, r[in.rn], in.imm, false); return true;
    case ADD_I8: r[in.rd] = add_flags(c, r[in.rd], in.imm, false); return true;
    case ADD_R:  r[in.rd] = add_flags(c, r[in.rn], r[in.rm], false); return true;
    case SUB_I3: r[in.rd] = sub_flags(c, r[in.rn], in.imm); return true;
    case SUB_I8: r[in.rd] = sub_flags(c, r[in.rd], in.imm); return true;
    case SUB_R:  r[in.rd] = sub_flags(c, r[in.rn], r[in.rm]); return true;
    case CMP_I:  sub_flags(c, r[in.rn], in.imm); return true;
    case CMP_R:  sub_flags(c, r[in.rn], r[in.rm]); return true;

    // logic
    case AND: r[in.rd] = logic_flags(c, r[in.rd] & r[in.rm]); return true;
    case ORR: r[in.rd] = logic_flags(c, r[in.rd] | r[in.rm]); return true;
    case EOR: r[in.rd] = logic_flags(c, r[in.rd] ^ r[in.rm]); return true;
    case BIC: r[in.rd] = logic_flags(c, r[in.rd] & ~r[in.rm]); return true;
    case MVN: r[in.rd] = logic_flags(c, ~r[in.rm]); return true;
    case TST: logic_flags(c, r[in.rn] & r[in.rm]); return true;

    // shifts. the decoder already turns LSR/ASR #0 into #32
    case LSL_I: r[in.rd] = shift_flags(c, LSL_C(r[in.rm], in.imm, c.c)); return true;
    case LSR_I: r[in.rd] = shift_flags(c, LSR_C(r[in.rm], in.imm, c.c)); return true;
    case ASR_I: r[in.rd] = shift_flags(c, ASR_C(r[in.rm], in.imm, c.c)); return true;
    // by register: only the bottom byte of Rm counts
    case LSL_R: r[in.rd] = shift_flags(c, LSL_C(r[in.rd], r[in.rm] & 0xFF, c.c)); return true;
    case LSR_R: r[in.rd] = shift_flags(c, LSR_C(r[in.rd], r[in.rm] & 0xFF, c.c)); return true;
    case ASR_R: r[in.rd] = shift_flags(c, ASR_C(r[in.rd], r[in.rm] & 0xFF, c.c)); return true;
    case ROR:   r[in.rd] = shift_flags(c, ROR_C(r[in.rd], r[in.rm] & 0xFF, c.c)); return true;

    // carry, negate, multiply
    case ADC: r[in.rd] = add_flags(c, r[in.rd], r[in.rm], c.c); return true;
    case SBC: r[in.rd] = add_flags(c, r[in.rd], ~r[in.rm], c.c); return true;
    case NEG: r[in.rd] = add_flags(c, ~r[in.rm], 0, true); return true;   // rsbs rd, rm, #0
    case CMN: add_flags(c, r[in.rn], r[in.rm], false); return true;
    case MUL: r[in.rd] = logic_flags(c, r[in.rm] * r[in.rd]); return true;

    // high registers and sp, no flags (except CMP_HI)
    case ADD_HI:  write_reg(c, in.rd, read_reg(c, in.rd) + read_reg(c, in.rm)); return true;
    case MOV_HI:  write_reg(c, in.rd, read_reg(c, in.rm)); return true;
    case CMP_HI:  sub_flags(c, read_reg(c, in.rn), read_reg(c, in.rm)); return true;
    case ADD_SPI: r[in.rd] = r[13] + in.imm; return true;
    case ADD_SP:  write_reg(c, 13, r[13] + in.imm); return true;
    case SUB_SP:  write_reg(c, 13, r[13] - in.imm); return true;

    default:
        return exec_branch(c, in);
    }
}
