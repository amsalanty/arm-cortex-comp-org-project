// branches.cpp: branches and calls. Owner: Member B.
//
// Belongs here: the branch half of exec_alu_branch(Cpu&, const Inst&).
//
// The pc rule the team agreed (cpu.h): a branch does all of its checks first, then writes
// cpu.r[15] = target and sets cpu.branched = true; step() then leaves pc alone.
// While a branch runs, cpu.r[15] still holds its own address, so "pc" in the manual is
// address + 4.
//
// - BCOND (A6-110): taken when the condition holds on N Z C V (A6.3, A6-93);
//   target = address + 4 + imm. Not taken: do nothing (step() adds 2).
//   Cond 1110 and 1111 never reach here: the decoder makes them UNDEF and SVC.
// - B (A6-110): target = address + 4 + imm, always taken.
// - BL (A6-113, 32-bit, size 4): lr = (address + 4) | 1; target = address + 4 + imm.
// - BX (A6-115): target = Rm. Bit 0 must be 1, else fault("INVSTATE") before pc changes;
//   pc = target with bit 0 cleared.
// - BLX register (A6-114): as BX, and lr = (address + 2) | 1.
//
// Tests to check against refiss: taken and not-taken for every condition, a backward branch,
// BL/BX call and return, BX to an even address (INVSTATE at the BX's own pc).

#include "alu.h"

// For now no branch op is handled, so everything returns false and step() reports UNDEFINED.
bool exec_branch(Cpu&, const Inst&) {
    return false;
}
