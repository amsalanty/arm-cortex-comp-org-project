// branches.cpp - B, B<cond>, BL, BX, BLX

#include "alu.h"

static void jump(Cpu& c, uint32_t target) {
    c.r[15] = target;
    c.branched = true;   // so step() doesn't add the size
}

// imm is the byte offset, already sign extended by the decoder
bool exec_branch(Cpu& c, const Inst& in) {
    uint32_t addr = c.r[15];   // pc in the manual = addr + 4

    switch (in.op) {
    case BCOND:
        if (ConditionPassed(c, in.cond)) jump(c, addr + 4 + in.imm);
        return true;

    case B:
        jump(c, addr + 4 + in.imm);
        return true;

    case BL:
        c.r[14] = (addr + 4) | 1;   // BL is 4 bytes long
        jump(c, addr + 4 + in.imm);
        return true;

    case BX: {
        uint32_t target = read_reg(c, in.rm);
        if ((target & 1) == 0) fault("INVSTATE");
        jump(c, target & ~1u);
        return true;
    }

    case BLX: {
        uint32_t target = read_reg(c, in.rm);   // read before writing lr (blx lr)
        if ((target & 1) == 0) fault("INVSTATE");
        c.r[14] = (addr + 2) | 1;
        jump(c, target & ~1u);
        return true;
    }

    default:
        return false;
    }
}
