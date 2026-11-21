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
