// decoder.cpp: the instruction decoder (foundation plan, step 5). Owner: Member A.
//
// Defines the four functions declared in src/decoder.h:
// - is32(h): true when h is the first half of a 32-bit instruction, i.e. its top 5 bits are
//   11101, 11110 or 11111. On the M0 the only 32-bit instruction we run is BL.
// - decode(addr, h, h2): fills one Inst. op = the encoding form (see enum Op), size = 2, or 4
//   for BL; d, n, m = register numbers; imm = already extracted, sign-extended and scaled;
//   cond = the 4-bit condition for BCOND; list = the register bitmask for PUSH/POP/LDM/STM.
//   Anything outside the supported subset is op = UNDEF (step() faults UNDEFINED on it).
// - disasm(in): the objdump-style text of one instruction, for --disasm.
// - disassemble(start, end): one line per instruction in [start, end), reading with peek16()
//   so it never faults. main() calls it with text_start / text_end from the loader.
//
// Decoding traps:
// - 1101 cccc: cond 1111 is SVC and cond 1110 is permanently UNDEFINED; only 0000-1101 are BCOND.
// - BL: I1 = NOT(J1 XOR S), I2 = NOT(J2 XOR S); the offset is sign-extended and doubled.
// - The trace's encoding column needs the raw bits (4 hex digits, 8 for BL); step() passes
//   h and h2 to trace_step(), so Inst does not need a raw field unless the team wants one.
// - SXTB, SXTH, UXTB, UXTH and REV are in enum Op but nobody owns their execution yet.
