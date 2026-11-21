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
