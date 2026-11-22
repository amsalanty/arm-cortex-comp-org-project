#include "decoder.h"
#include <cstdio>
using namespace std;

static const char* R[16] = {"r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "sl", "fp", "ip", "sp", "lr", "pc"};	// objdump's names for r10-r12

// sign-extend the low `bits` bits of val
static uint32_t sext(uint32_t val, int bits)
{
	uint32_t sign = 1u << (bits - 1);	// only the sign bit set
	return (val ^ sign) - sign;
}

bool is32(uint16_t h)
{
	return (h >> 11) >= 0x1D;	// 11101, 11110, 11111
}

// objdump's text for real M0 instructions outside our subset (they still fault UNDEFINED)
static string other16(uint16_t h)
{
	char buf[32];
	if ((h & 0xFF00) == 0xBE00)
		snprintf(buf, sizeof buf, "bkpt\t0x%04x", h & 0xFF);
	else if ((h & 0xFF00) == 0xDE00)
		snprintf(buf, sizeof buf, "udf\t#%d", h & 0xFF);
	else if ((h & 0xFFC0) == 0xBA40)
		snprintf(buf, sizeof buf, "rev16\t%s, %s", R[h & 7], R[h >> 3 & 7]);
	else if ((h & 0xFFC0) == 0xBAC0)
		snprintf(buf, sizeof buf, "revsh\t%s, %s", R[h & 7], R[h >> 3 & 7]);
	else if (h == 0xB662)
		snprintf(buf, sizeof buf, "cpsie\ti");
	else if (h == 0xB672)
		snprintf(buf, sizeof buf, "cpsid\ti");
	else if (h == 0xBF10)
		snprintf(buf, sizeof buf, "yield");
	else if (h == 0xBF20)
		snprintf(buf, sizeof buf, "wfe");
	else if (h == 0xBF30)
		snprintf(buf, sizeof buf, "wfi");
	else if (h == 0xBF40)
		snprintf(buf, sizeof buf, "sev");
	else
		snprintf(buf, sizeof buf, ".short\t0x%04x", h);
	return buf;
}

static string other32(uint16_t h, uint16_t h2)
{
	char buf[32];
	if (h == 0xF3BF && h2 == 0x8F4F)
		snprintf(buf, sizeof buf, "dsb\tsy");
	else if (h == 0xF3BF && h2 == 0x8F5F)
		snprintf(buf, sizeof buf, "dmb\tsy");
	else if (h == 0xF3BF && h2 == 0x8F6F)
		snprintf(buf, sizeof buf, "isb\tsy");
	else
		snprintf(buf, sizeof buf, ".word\t0x%04x%04x", h, h2);
	return buf;
}

Inst decode(uint32_t addr, uint16_t h, uint16_t h2)
{
	Inst in;
	in.addr = addr;
	if (is32(h))
	{
		// BL is the only 32-bit instruction we run. Anything else keeps size 2, so a literal
		// like 0xFFFF1234 in .text can't swallow the next instruction in --disasm.
		// Running it still faults UNDEFINED since op stays UNDEF.
		if ((h & 0xF800) == 0xF000 && (h2 & 0xD000) == 0xD000)
		{
			in.size = 4;
			uint32_t s = h >> 10 & 1;
			uint32_t i1 = !((h2 >> 13 & 1) ^ s);
			uint32_t i2 = !((h2 >> 11 & 1) ^ s);
			uint32_t off = s << 24 | i1 << 23 | i2 << 22 | (h & 0x3FFu) << 12 | (h2 & 0x7FFu) << 1;
			in.op = BL;
			in.imm = sext(off, 25);
		}
		else
		{
			in.text = other32(h, h2);
		}
		return in;
	}
	int lo = h & 7;	// bits 2:0
	int mid = h >> 3 & 7;	// bits 5:3
	int top = h >> 8 & 7;	// bits 10:8
	int imm5 = h >> 6 & 31;
	int imm8 = h & 0xFF;
	switch (h >> 11)
	{
		case 0x00:
			in.op = LSL_I;
			in.rd = lo;
			in.rm = mid;
			in.imm = imm5;
			break;
		case 0x01:
			in.op = LSR_I;
			in.rd = lo;
			in.rm = mid;
			in.imm = imm5 ? imm5 : 32;
			break;
		case 0x02:
			in.op = ASR_I;
			in.rd = lo;
			in.rm = mid;
			in.imm = imm5 ? imm5 : 32;
			break;
		case 0x03:
			// ADD_R, SUB_R, ADD_I3, SUB_I3 are in encoding order (bits 10:9)
			in.op = Op(ADD_R + (h >> 9 & 3));
			in.rd = lo;
			in.rn = mid;
			in.rm = h >> 6 & 7;
			in.imm = h >> 6 & 7;
			break;
		case 0x04:
		case 0x05:
		case 0x06:
		case 0x07:
			// MOV_I, CMP_I, ADD_I8, SUB_I8
			in.op = Op(MOV_I + (h >> 11 & 3));
			in.rd = top;
			in.rn = top;
			in.imm = imm8;
			break;
		case 0x08:
			if (!(h & 0x400))
			{
				// AND ... MVN are in encoding order (bits 9:6); r[rd] = r[rn] op r[rm]
				in.op = Op(AND + (h >> 6 & 15));
				in.rd = lo;
				in.rn = lo;
				in.rm = mid;
			}
			else
			{
				int dn = (h >> 4 & 8) | lo;	// DN:Rdn
				in.rm = h >> 3 & 15;
				switch (h >> 8 & 3)
				{
					case 0:
						in.op = ADD_HI;
						in.rd = dn;
						in.rn = dn;
						break;
					case 1:
						in.op = CMP_HI;
						in.rd = dn;
						in.rn = dn;
						break;
					case 2:
						in.op = MOV_HI;
						in.rd = dn;
						in.rn = dn;
						break;
					case 3:
						if (lo == 0)	// bits 2:0 must be 0
							in.op = (h & 0x80) ? BLX : BX;
						else
							in.text = other16(h);
						break;
				}
			}
			break;
		case 0x09:
			in.op = LDR_LIT;
			in.rd = top;
			in.imm = imm8 << 2;
			break;
		case 0x0A:
		case 0x0B:
			// STR_R ... LDRSH_R are in encoding order (bits 11:9)
			in.op = Op(STR_R + (h >> 9 & 7));
			in.rd = lo;
			in.rn = mid;
			in.rm = h >> 6 & 7;
			break;
		case 0x0C:
			in.op = STR_I;
			in.rd = lo;
			in.rn = mid;
			in.imm = imm5 << 2;
			break;
		case 0x0D:
			in.op = LDR_I;
			in.rd = lo;
			in.rn = mid;
			in.imm = imm5 << 2;
			break;
		case 0x0E:
			in.op = STRB_I;
			in.rd = lo;
			in.rn = mid;
			in.imm = imm5;
			break;
		case 0x0F:
			in.op = LDRB_I;
			in.rd = lo;
			in.rn = mid;
			in.imm = imm5;
			break;
		case 0x10:
			in.op = STRH_I;
			in.rd = lo;
			in.rn = mid;
			in.imm = imm5 << 1;
			break;
		case 0x11:
			in.op = LDRH_I;
			in.rd = lo;
			in.rn = mid;
			in.imm = imm5 << 1;
			break;
		case 0x12:
			in.op = STR_SP;
			in.rd = top;
			in.imm = imm8 << 2;
			break;
		case 0x13:
			in.op = LDR_SP;
			in.rd = top;
			in.imm = imm8 << 2;
			break;
		case 0x14:
			in.op = ADR;
			in.rd = top;
			in.imm = imm8 << 2;
			break;
		case 0x15:
			in.op = ADD_SPI;
			in.rd = top;
			in.imm = imm8 << 2;
			break;
		case 0x16:
		case 0x17:
			if ((h & 0xFF00) == 0xB000)
			{
				in.op = (h & 0x80) ? SUB_SP : ADD_SP;
				in.imm = (h & 0x7F) << 2;
			}
			else if ((h & 0xFF00) == 0xB200)
			{
				// SXTH, SXTB, UXTH, UXTB are in encoding order (bits 7:6)
				in.op = Op(SXTH + (h >> 6 & 3));
				in.rd = lo;
				in.rm = mid;
			}
			else if ((h & 0xFE00) == 0xB400)
			{
				in.op = PUSH;
				in.list = imm8 | (h >> 8 & 1) << 14;	// R bit = lr
			}
			else if ((h & 0xFE00) == 0xBC00)
			{
				in.op = POP;
				in.list = imm8 | (h >> 8 & 1) << 15;	// P bit = pc
			}
			else if ((h & 0xFFC0) == 0xBA00)
			{
				in.op = REV;
				in.rd = lo;
				in.rm = mid;
			}
			else if (h == 0xBF00)
			{
				in.op = NOP;
			}
			else
			{
				in.text = other16(h);
			}
			break;
		case 0x18:
			in.op = STM;
			in.rn = top;
			in.list = imm8;
			break;
		case 0x19:
			in.op = LDM;
			in.rn = top;
			in.list = imm8;
			break;
		case 0x1A:
		case 0x1B:
			in.cond = h >> 8 & 15;
			if (in.cond == 15)
			{
				in.op = SVC;
				in.imm = imm8;
			}
			else if (in.cond == 14)
			{
				in.text = other16(h);	// UDF
			}
			else
			{
				in.op = BCOND;
				in.imm = sext(imm8 << 1, 9);
			}
			break;
		case 0x1C:
			in.op = B;
			in.imm = sext((h & 0x7FF) << 1, 12);
			break;
	}
	return in;
}

static string reglist(int list)
{
	string s = "{";
	for (int i = 0; i < 16; i++)
	{
		if (list >> i & 1)
		{
			if (s.size() > 1)
				s += ", ";
			s += R[i];
		}
	}
	return s + "}";
}

string disasm(const Inst& in)
{
	static const char* dp[16] = {"ands", "eors", "lsls", "lsrs", "asrs", "adcs", "sbcs", "rors", "tst", "negs", "cmp", "cmn", "orrs", "muls", "bics", "mvns"};
	static const char* rr[8] = {"str", "strh", "strb", "ldrsb", "ldr", "ldrh", "ldrb", "ldrsh"};
	static const char* ext[4] = {"sxth", "sxtb", "uxth", "uxtb"};
	static const char* cc[14] = {"eq", "ne", "cs", "cc", "mi", "pl", "vs", "vc", "hi", "ls", "ge", "lt", "gt", "le"};
	const char* d = R[in.rd];
	const char* n = R[in.rn];
	const char* m = R[in.rm];
	uint32_t target = in.addr + 4 + in.imm;
	char buf[64];
	switch (in.op)
	{
		case LSL_I:
			if (in.imm == 0)
				snprintf(buf, sizeof buf, "movs\t%s, %s", d, m);
			else
				snprintf(buf, sizeof buf, "lsls\t%s, %s, #%u", d, m, in.imm);
			break;
		case LSR_I:
			snprintf(buf, sizeof buf, "lsrs\t%s, %s, #%u", d, m, in.imm);
			break;
		case ASR_I:
			snprintf(buf, sizeof buf, "asrs\t%s, %s, #%u", d, m, in.imm);
			break;
		case ADD_R:
			snprintf(buf, sizeof buf, "adds\t%s, %s, %s", d, n, m);
			break;
		case SUB_R:
			snprintf(buf, sizeof buf, "subs\t%s, %s, %s", d, n, m);
			break;
		case ADD_I3:
			snprintf(buf, sizeof buf, "adds\t%s, %s, #%u", d, n, in.imm);
			break;
		case SUB_I3:
			snprintf(buf, sizeof buf, "subs\t%s, %s, #%u", d, n, in.imm);
			break;
		case MOV_I:
			snprintf(buf, sizeof buf, "movs\t%s, #%u", d, in.imm);
			break;
		case CMP_I:
			snprintf(buf, sizeof buf, "cmp\t%s, #%u", n, in.imm);
			break;
		case ADD_I8:
			snprintf(buf, sizeof buf, "adds\t%s, #%u", d, in.imm);
			break;
		case SUB_I8:
			snprintf(buf, sizeof buf, "subs\t%s, #%u", d, in.imm);
			break;
		case AND:
		case EOR:
		case LSL_R:
		case LSR_R:
		case ASR_R:
		case ADC:
		case SBC:
		case ROR:
		case TST:
		case NEG:
		case CMP_R:
		case CMN:
		case ORR:
		case MUL:
		case BIC:
		case MVN:
			snprintf(buf, sizeof buf, "%s\t%s, %s", dp[in.op - AND], d, m);
			break;
		case ADD_HI:
			snprintf(buf, sizeof buf, "add\t%s, %s", d, m);
			break;
		case CMP_HI:
			snprintf(buf, sizeof buf, "cmp\t%s, %s", n, m);
			break;
		case MOV_HI:
			if (in.rd == 8 && in.rm == 8)	// objdump's name for mov r8, r8
				snprintf(buf, sizeof buf, "nop");
			else
				snprintf(buf, sizeof buf, "mov\t%s, %s", d, m);
			break;
		case BX:
			snprintf(buf, sizeof buf, "bx\t%s", m);
			break;
		case BLX:
			snprintf(buf, sizeof buf, "blx\t%s", m);
			break;
		case LDR_LIT:
			snprintf(buf, sizeof buf, "ldr\t%s, [pc, #%u]", d, in.imm);
			break;
		case ADR:
			snprintf(buf, sizeof buf, "add\t%s, pc, #%u", d, in.imm);
			break;
		case STR_R:
		case STRH_R:
		case STRB_R:
		case LDRSB_R:
		case LDR_R:
		case LDRH_R:
		case LDRB_R:
		case LDRSH_R:
			snprintf(buf, sizeof buf, "%s\t%s, [%s, %s]", rr[in.op - STR_R], d, n, m);
			break;
		case STR_I:
			snprintf(buf, sizeof buf, "str\t%s, [%s, #%u]", d, n, in.imm);
			break;
		case LDR_I:
			snprintf(buf, sizeof buf, "ldr\t%s, [%s, #%u]", d, n, in.imm);
			break;
		case STRB_I:
			snprintf(buf, sizeof buf, "strb\t%s, [%s, #%u]", d, n, in.imm);
			break;
		case LDRB_I:
			snprintf(buf, sizeof buf, "ldrb\t%s, [%s, #%u]", d, n, in.imm);
			break;
		case STRH_I:
			snprintf(buf, sizeof buf, "strh\t%s, [%s, #%u]", d, n, in.imm);
			break;
		case LDRH_I:
			snprintf(buf, sizeof buf, "ldrh\t%s, [%s, #%u]", d, n, in.imm);
			break;
		case STR_SP:
			snprintf(buf, sizeof buf, "str\t%s, [sp, #%u]", d, in.imm);
			break;
		case LDR_SP:
			snprintf(buf, sizeof buf, "ldr\t%s, [sp, #%u]", d, in.imm);
			break;
		case ADD_SPI:
			snprintf(buf, sizeof buf, "add\t%s, sp, #%u", d, in.imm);
			break;
		case ADD_SP:
			snprintf(buf, sizeof buf, "add\tsp, #%u", in.imm);
			break;
		case SUB_SP:
			snprintf(buf, sizeof buf, "sub\tsp, #%u", in.imm);
			break;
		case SXTH:
		case SXTB:
		case UXTH:
		case UXTB:
			snprintf(buf, sizeof buf, "%s\t%s, %s", ext[in.op - SXTH], d, m);
			break;
		case REV:
			snprintf(buf, sizeof buf, "rev\t%s, %s", d, m);
			break;
		case PUSH:
			snprintf(buf, sizeof buf, "push\t%s", reglist(in.list).c_str());
			break;
		case POP:
			snprintf(buf, sizeof buf, "pop\t%s", reglist(in.list).c_str());
			break;
		case STM:
			snprintf(buf, sizeof buf, "stmia\t%s!, %s", n, reglist(in.list).c_str());
			break;
		case LDM:
			// no writeback (no !) when the base is also loaded
			snprintf(buf, sizeof buf, "ldmia\t%s%s, %s", n, (in.list >> in.rn & 1) ? "" : "!", reglist(in.list).c_str());
			break;
		case BCOND:
			snprintf(buf, sizeof buf, "b%s.n\t%x", cc[in.cond], target);
			break;
		case B:
			snprintf(buf, sizeof buf, "b.n\t%x", target);
			break;
		case BL:
			snprintf(buf, sizeof buf, "bl\t%x", target);
			break;
		case SVC:
			snprintf(buf, sizeof buf, "svc\t%u", in.imm);
			break;
		case NOP:
			snprintf(buf, sizeof buf, "nop");
			break;
		case UNDEF:
			return in.text;
	}
	return buf;
}

// one objdump-style line per instruction in [start, end); peek16 never faults
void disassemble(uint32_t start, uint32_t end)
{
	uint32_t addr = start;
	while (addr < end)
	{
		uint16_t h = peek16(addr);
		uint16_t h2 = is32(h) ? peek16(addr + 2) : 0;
		Inst in = decode(addr, h, h2);
		if (in.size == 4)
			printf("%08x:\t%04x %04x\t%s\n", addr, h, h2, disasm(in).c_str());
		else
			printf("%08x:\t%04x     \t%s\n", addr, h, disasm(in).c_str());
		addr += in.size;
	}
}
