#include "decoder.h"
using namespace std;

vector<MemWrite> instruction_writes;

static void store(uint32_t a, int size, uint32_t v) {
    if (size == 4) write32(a, v);
    else if (size == 2) write16(a, v);
    else write8(a, v);
    instruction_writes.push_back({a, size, v});
}

// loads, stores, adr, push, pop, ldm, stm
// returns false if the instruction isn't one of these
bool exec_mem(Cpu& c, const Inst& in) {
    uint32_t* r = c.r;
    uint32_t pc = r[15] + 4;  // reading pc gives the current address + 4

    switch (in.op) {
    case LDR_LIT: r[in.d] = read32((pc & ~3u) + in.imm); break;
    case ADR:     r[in.d] = (pc & ~3u) + in.imm; break;

    case STR_R:   store(r[in.n] + r[in.m], 4, r[in.d]); break;
    case STRH_R:  store(r[in.n] + r[in.m], 2, r[in.d] & 0xffff); break;
    case STRB_R:  store(r[in.n] + r[in.m], 1, r[in.d] & 0xff); break;
    case LDR_R:   r[in.d] = read32(r[in.n] + r[in.m]); break;
    case LDRH_R:  r[in.d] = read16(r[in.n] + r[in.m]); break;
    case LDRB_R:  r[in.d] = read8(r[in.n] + r[in.m]); break;
    case LDRSH_R: r[in.d] = (int16_t)read16(r[in.n] + r[in.m]); break;
    case LDRSB_R: r[in.d] = (int8_t)read8(r[in.n] + r[in.m]); break;

    case STR_I:  store(r[in.n] + in.imm, 4, r[in.d]); break;
    case STRH_I: store(r[in.n] + in.imm, 2, r[in.d] & 0xffff); break;
    case STRB_I: store(r[in.n] + in.imm, 1, r[in.d] & 0xff); break;
    case LDR_I:  r[in.d] = read32(r[in.n] + in.imm); break;
    case LDRH_I: r[in.d] = read16(r[in.n] + in.imm); break;
    case LDRB_I: r[in.d] = read8(r[in.n] + in.imm); break;

    case STR_SP: store(r[13] + in.imm, 4, r[in.d]); break;
    case LDR_SP: r[in.d] = read32(r[13] + in.imm); break;

    case PUSH: {
        int count = __builtin_popcount(in.list);
        uint32_t a = r[13] - 4 * count;
        r[13] = a;
        // lowest register at the lowest address, lr (bit 14) last
        for (int i = 0; i < 15; i++) {
            if (in.list >> i & 1) {
                store(a, 4, r[i]);
                a += 4;
            }
        }
        break;
    }
    case POP: {
        uint32_t a = r[13];
        for (int i = 0; i < 8; i++) {
            if (in.list >> i & 1) {
                r[i] = read32(a);
                a += 4;
            }
        }
        bool to_pc = in.list >> 15 & 1;
        uint32_t v = 0;
        if (to_pc) {
            v = read32(a);
            a += 4;
        }
        r[13] = a;
        if (to_pc) {
            if (!(v & 1)) fault("INVSTATE");
            r[15] = v & ~1u;
            c.branched = true;
        }
        break;
    }
    case STM: {
        uint32_t a = r[in.n];
        for (int i = 0; i < 8; i++) {
            if (in.list >> i & 1) {
                store(a, 4, r[i]);
                a += 4;
            }
        }
        r[in.n] = a;
        break;
    }
    case LDM: {
        uint32_t a = r[in.n];
        for (int i = 0; i < 8; i++) {
            if (in.list >> i & 1) {
                r[i] = read32(a);
                a += 4;
            }
        }
        if (!(in.list >> in.n & 1)) r[in.n] = a;  // writeback only if the base isn't in the list
        break;
    }
    default:
        return false;
    }
    return true;
}
