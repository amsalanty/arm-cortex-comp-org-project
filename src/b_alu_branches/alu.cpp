// alu.cpp: data-processing instructions and the APSR flags. Owner: Member B.
//
// Belongs here:
// - The helper definitions declared in alu.h.
// - The data-processing half of exec_alu_branch(Cpu&, const Inst&) (declared in decoder.h):
//   returns true when it executed the op, false when the op is not Member B's.
//
// Ops and which flags they set (ARMv6-M, DDI0419):
// - NZCV: ADD_R, ADD_I3, ADD_I8, SUB_R, SUB_I3, SUB_I8, ADC, SBC, NEG (RSB #0), CMP_I, CMP_R,
//   CMN, CMP_HI.
// - NZC:  LSL_I, LSR_I, ASR_I, LSL_R, LSR_R, ASR_R, ROR (MOVS Rd, Rm is LSL #0: C unchanged).
// - NZ:   AND, ORR, EOR, BIC, MVN, TST, MOV_I, MUL.
// - none: ADD_HI, MOV_HI, ADD_SPI, ADD_SP, SUB_SP.
//
// Manual pages: ADC A6-100; ADD A6-101..105; ASR A6-108/109; CMP A6-117/118; LSL A6-135/136;
// LSR A6-137/138; MOV A6-139..141; MUL A6-143; ROR A6-153; RSB A6-154; SBC A6-155;
// SUB A6-164..166; APSR A2-36.
//
// Traps:
// - Reading pc as an operand (ADD_HI, MOV_HI, CMP_HI with Rm = pc) gives address + 4.
// - MOV_HI or ADD_HI with Rd = pc is a branch: write pc with bit 0 cleared and set branched.
// - Shift by register uses only the bottom byte of Rm; amount 0 leaves the value and C alone.

#include "alu.h"

// ---- AddWithCarry ----
// Do the sum twice, wider than 32 bits: once unsigned, once signed. If cutting the sum
// back to 32 bits changes its unsigned value there was a carry; if it changes its signed
// value there was an overflow.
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

// ---- flags and registers ----

void set_nz(Cpu& c, uint32_t result) {
    c.n = (result >> 31) & 1;
    c.z = (result == 0);
}

uint32_t read_reg(const Cpu& c, int n) {
    if (n == 15) return c.r[15] + 4;   // r[15] holds the instruction's own address
    return c.r[n];
}

// ---- shifts with carry out ----

ShiftResult LSL_C(uint32_t x, uint32_t amount, bool carry_in) {
    if (amount == 0) return {x, carry_in};
    if (amount < 32) return {x << amount, ((x >> (32 - amount)) & 1) != 0};
    if (amount == 32) return {0, (x & 1) != 0};          // the last bit out is bit 0
    return {0, false};
}

ShiftResult LSR_C(uint32_t x, uint32_t amount, bool carry_in) {
    if (amount == 0) return {x, carry_in};
    if (amount < 32) return {x >> amount, ((x >> (amount - 1)) & 1) != 0};
    if (amount == 32) return {0, (x >> 31) != 0};        // the last bit out is bit 31
    return {0, false};
}

ShiftResult ASR_C(uint32_t x, uint32_t amount, bool carry_in) {
    if (amount == 0) return {x, carry_in};
    if (amount < 32) return {(uint32_t)((int32_t)x >> amount), ((x >> (amount - 1)) & 1) != 0};
    bool sign = (x >> 31) != 0;                          // 32 and over: all copies of bit 31
    return {sign ? 0xFFFFFFFFu : 0u, sign};
}

ShiftResult ROR_C(uint32_t x, uint32_t amount, bool carry_in) {
    if (amount == 0) return {x, carry_in};
    uint32_t m = amount % 32;
    uint32_t result = (m == 0) ? x : (x >> m) | (x << (32 - m));
    return {result, (result >> 31) != 0};                // C = bit 31 of the result
}

// ---- exec_alu_branch: the data-processing ops ----
//
// Inst fields, as the decoder fills them (same rule as memops.cpp: the manual's names):
//   d = Rd, Rdn or Rdm (the register written; for 2-operand ops also the first operand)
//   n = Rn (the first operand when it has its own field: ADD_R/I3, SUB_R/I3, CMP, CMN, TST,
//       NEG, MUL, CMP_HI)
//   m = Rm;  imm = the immediate, already scaled (ADD_SPI, ADD_SP, SUB_SP: imm8/imm7 x 4).
//   LSR_I and ASR_I: an encoded shift of 0 means 32; imm = 0 or imm = 32 both work here.

// Flag-setting wrappers, so each case is one line.
static uint32_t add_flags(Cpu& c, uint32_t x, uint32_t y, bool carry_in) {   // NZCV
    AddResult a = AddWithCarry(x, y, carry_in);
    set_nz(c, a.result);
    c.c = a.carry;
    c.v = a.overflow;
    return a.result;
}

static uint32_t sub_flags(Cpu& c, uint32_t x, uint32_t y) {   // x - y = x + NOT(y) + 1, NZCV
    return add_flags(c, x, ~y, true);
}

static uint32_t logic_flags(Cpu& c, uint32_t result) {        // NZ; C and V unchanged
    set_nz(c, result);
    return result;
}

static uint32_t shift_flags(Cpu& c, ShiftResult s) {          // NZC; V unchanged
    set_nz(c, s.result);
    c.c = s.carry;
    return s.result;
}

// Writing a high register: pc is a branch (bit 0 cleared), sp keeps bits 1:0 clear.
static void write_reg(Cpu& c, int d, uint32_t v) {
    if (d == 15) {
        c.r[15] = v & ~1u;
        c.branched = true;
    } else if (d == 13) {
        c.r[13] = v & ~3u;
    } else {
        c.r[d] = v;
    }
}

// Returns true when it ran the op. Anything that is not an ALU op goes to exec_branch,
// which returns false for ops that are not Member B's at all.
bool exec_alu_branch(Cpu& c, const Inst& in) {
    uint32_t* r = c.r;

    switch (in.op) {
    // ---- Checklist 3: moves, add and subtract ----
    case MOV_I:  r[in.d] = logic_flags(c, in.imm); return true;                // NZ, C unchanged
    case ADD_I3: r[in.d] = add_flags(c, r[in.n], in.imm, false); return true;
    case ADD_I8: r[in.d] = add_flags(c, r[in.d], in.imm, false); return true;
    case ADD_R:  r[in.d] = add_flags(c, r[in.n], r[in.m], false); return true;
    case SUB_I3: r[in.d] = sub_flags(c, r[in.n], in.imm); return true;
    case SUB_I8: r[in.d] = sub_flags(c, r[in.d], in.imm); return true;
    case SUB_R:  r[in.d] = sub_flags(c, r[in.n], r[in.m]); return true;
    case CMP_I:  sub_flags(c, r[in.n], in.imm); return true;                   // flags only
    case CMP_R:  sub_flags(c, r[in.n], r[in.m]); return true;

    // ---- Checklist 4: logic (NZ only) ----
    case AND: r[in.d] = logic_flags(c, r[in.d] & r[in.m]); return true;
    case ORR: r[in.d] = logic_flags(c, r[in.d] | r[in.m]); return true;
    case EOR: r[in.d] = logic_flags(c, r[in.d] ^ r[in.m]); return true;
    case BIC: r[in.d] = logic_flags(c, r[in.d] & ~r[in.m]); return true;
    case MVN: r[in.d] = logic_flags(c, ~r[in.m]); return true;
    case TST: logic_flags(c, r[in.n] & r[in.m]); return true;                  // flags only

    // ---- Checklist 5: shifts (NZC) ----
    // Immediate: shift Rm into Rd. LSL #0 is MOVS Rd, Rm (C unchanged); LSR/ASR #0 mean #32.
    case LSL_I: r[in.d] = shift_flags(c, LSL_C(r[in.m], in.imm, c.c)); return true;
    case LSR_I: r[in.d] = shift_flags(c, LSR_C(r[in.m], in.imm ? in.imm : 32, c.c)); return true;
    case ASR_I: r[in.d] = shift_flags(c, ASR_C(r[in.m], in.imm ? in.imm : 32, c.c)); return true;
    // Register: shift Rdn by the bottom byte of Rm (amount 0 leaves the value and C alone).
    case LSL_R: r[in.d] = shift_flags(c, LSL_C(r[in.d], r[in.m] & 0xFF, c.c)); return true;
    case LSR_R: r[in.d] = shift_flags(c, LSR_C(r[in.d], r[in.m] & 0xFF, c.c)); return true;
    case ASR_R: r[in.d] = shift_flags(c, ASR_C(r[in.d], r[in.m] & 0xFF, c.c)); return true;
    case ROR:   r[in.d] = shift_flags(c, ROR_C(r[in.d], r[in.m] & 0xFF, c.c)); return true;

    // ---- Checklist 6: carry chain and multiply ----
    case ADC: r[in.d] = add_flags(c, r[in.d], r[in.m], c.c); return true;
    case SBC: r[in.d] = add_flags(c, r[in.d], ~r[in.m], c.c); return true;    // C = no borrow
    case NEG: r[in.d] = add_flags(c, ~r[in.n], 0, true); return true;         // RSBS Rd, Rn, #0
    case CMN: add_flags(c, r[in.n], r[in.m], false); return true;             // flags only
    case MUL: r[in.d] = logic_flags(c, r[in.n] * r[in.d]); return true;       // low 32 bits; NZ

    // ---- Checklist 7: high registers and sp (no flags, except CMP_HI) ----
    case ADD_HI: write_reg(c, in.d, read_reg(c, in.d) + read_reg(c, in.m)); return true;
    case MOV_HI: write_reg(c, in.d, read_reg(c, in.m)); return true;
    case CMP_HI: sub_flags(c, read_reg(c, in.n), read_reg(c, in.m)); return true;
    case ADD_SPI: r[in.d] = r[13] + in.imm; return true;                      // ADD Rd, sp, #imm
    case ADD_SP:  write_reg(c, 13, r[13] + in.imm); return true;              // ADD sp, sp, #imm
    case SUB_SP:  write_reg(c, 13, r[13] - in.imm); return true;              // SUB sp, sp, #imm

    default:
        return exec_branch(c, in);
    }
}
