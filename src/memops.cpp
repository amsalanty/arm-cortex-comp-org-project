#include "decoder.h"
#include <cstdio>
using namespace std;

vector<MemWrite> instruction_writes;

// logging is done here and not in write32/16/8 because svc READ also writes memory and those writes aren't supposed to show up in the trace
static void store(uint32_t addr, int size, uint32_t val)
{
	if (size == 4)
		write32(addr, val);
	else if (size == 2)
		write16(addr, val);
	else
		write8(addr, val);
	instruction_writes.push_back({addr, size, val});
}

// false means not one of our instructions
bool exec_mem(Cpu& cpu, const Inst& in)
{
	uint32_t* reg = cpu.r;
	uint32_t pc = reg[15] + 4;
	switch (in.op)
	{
		// Load Word PC Relative: ldr rd, [pc, #imm]
		case LDR_LIT:
			reg[in.rd] = read32((pc & ~3u) + in.imm);
			break;
		// Address Of Label: adr rd, label
		case ADR:
			reg[in.rd] = (pc & ~3u) + in.imm;
			break;
		// Store Word: str rd, [rn, rm]
		case STR_R:
			store(reg[in.rn] + reg[in.rm], 4, reg[in.rd]);
			break;
		// Store Halfword: strh rd, [rn, rm]
		case STRH_R:
			store(reg[in.rn] + reg[in.rm], 2, reg[in.rd] & 0xffff);
			break;
		// Store Byte: strb rd, [rn, rm]
		case STRB_R:
			store(reg[in.rn] + reg[in.rm], 1, reg[in.rd] & 0xff);
			break;
		// Load Word: ldr rd, [rn, rm]
		case LDR_R:
			reg[in.rd] = read32(reg[in.rn] + reg[in.rm]);
			break;
		// Load Halfword: ldrh rd, [rn, rm]
		case LDRH_R:
			reg[in.rd] = read16(reg[in.rn] + reg[in.rm]);
			break;
		// Load Byte: ldrb rd, [rn, rm]
		case LDRB_R:
			reg[in.rd] = read8(reg[in.rn] + reg[in.rm]);
			break;
		// Load Signed Halfword: ldrsh rd, [rn, rm]
		case LDRSH_R:
			reg[in.rd] = (int16_t)read16(reg[in.rn] + reg[in.rm]);
			break;
		// Load Signed Byte: ldrsb rd, [rn, rm]
		case LDRSB_R:
			reg[in.rd] = (int8_t)read8(reg[in.rn] + reg[in.rm]);
			break;
		// Store Word: str rd, [rn, #imm]
		case STR_I:
			store(reg[in.rn] + in.imm, 4, reg[in.rd]);
			break;
		// Store Halfword: strh rd, [rn, #imm]
		case STRH_I:
			store(reg[in.rn] + in.imm, 2, reg[in.rd] & 0xffff);
			break;
		// Store Byte: strb rd, [rn, #imm]
		case STRB_I:
			store(reg[in.rn] + in.imm, 1, reg[in.rd] & 0xff);
			break;
		// Load Word: ldr rd, [rn, #imm]
		case LDR_I:
			reg[in.rd] = read32(reg[in.rn] + in.imm);
			break;
		// Load Halfword: ldrh rd, [rn, #imm]
		case LDRH_I:
			reg[in.rd] = read16(reg[in.rn] + in.imm);
			break;
		// Load Byte: ldrb rd, [rn, #imm]
		case LDRB_I:
			reg[in.rd] = read8(reg[in.rn] + in.imm);
			break;
		// Store Word On Stack: str rd, [sp, #imm]
		case STR_SP:
			store(reg[13] + in.imm, 4, reg[in.rd]);
			break;
		// Load Word From Stack: ldr rd, [sp, #imm]
		case LDR_SP:
			reg[in.rd] = read32(reg[13] + in.imm);
			break;
		// Push Registers: push {list}
		case PUSH:
		{
			int count = __builtin_popcount(in.list);
			uint32_t addr = reg[13] - 4 * count;
			reg[13] = addr;
			for (int i = 0; i < 15; i++)
			{
				if (in.list >> i & 1)
				{
					store(addr, 4, reg[i]);
					addr += 4;
				}
			}
			break;
		}
		// Pop Registers: pop {list}
		case POP:
		{
			uint32_t addr = reg[13];
			for (int i = 0; i < 8; i++)
			{
				if (in.list >> i & 1)
				{
					reg[i] = read32(addr);
					addr += 4;
				}
			}
			bool to_pc = in.list >> 15 & 1;
			uint32_t new_pc = 0;
			if (to_pc)
			{
				new_pc = read32(addr);
				addr += 4;
			}
			reg[13] = addr;
			if (to_pc)
			{
				if (!(new_pc & 1))
					fault("INVSTATE");
				reg[15] = new_pc & ~1u;
				cpu.branched = true;
			}
			break;
		}
		// Store Multiple: stmia rn!, {list}
		case STM:
		{
			uint32_t addr = reg[in.rn];
			for (int i = 0; i < 8; i++)
			{
				if (in.list >> i & 1)
				{
					store(addr, 4, reg[i]);
					addr += 4;
				}
			}
			reg[in.rn] = addr;
			break;
		}
		// Load Multiple: ldmia rn!, {list}
		case LDM:
		{
			uint32_t addr = reg[in.rn];
			for (int i = 0; i < 8; i++)
			{
				if (in.list >> i & 1)
				{
					reg[i] = read32(addr);
					addr += 4;
				}
			}
			if (!(in.list >> in.rn & 1))
				reg[in.rn] = addr;
			break;
		}
		// Sign Extend Byte: sxtb rd, rm
		case SXTB:
			reg[in.rd] = (int8_t)reg[in.rm];
			break;
		// Sign Extend Halfword: sxth rd, rm
		case SXTH:
			reg[in.rd] = (int16_t)reg[in.rm];
			break;
		// Zero Extend Byte: uxtb rd, rm
		case UXTB:
			reg[in.rd] = (uint8_t)reg[in.rm];
			break;
		// Zero Extend Halfword: uxth rd, rm
		case UXTH:
			reg[in.rd] = (uint16_t)reg[in.rm];
			break;
		// Reverse Bytes: rev rd, rm
		case REV:
		{
			uint32_t m = reg[in.rm];
			uint32_t d = m >> 24;
			d += m << 24;
			d += (m & 0xFF00) << 8;
			d += (m & 0xFF0000) >> 8;
			reg[in.rd] = d;
			break;
		}
		default:
			return false;
	}
	return true;
}

// extra cycles for data memory accesses: 1 per load/store, 1 per register for push/pop/ldm/stm
int mem_cycles(const Inst& in)
{
	if (in.op == PUSH || in.op == POP || in.op == STM || in.op == LDM)
	{
		int count = 0;
		for (int i = 0; i < 16; i++)
			if (in.list & (1 << i))
				count++;
		return count;
	}
	if (in.op >= LDR_LIT && in.op <= LDR_SP)
		return 1;
	return 0;
}

// reads everything before printing so a bad address faults with nothing printed, like refiss
void dump_mem(uint32_t addr, uint32_t n)
{
	vector<uint8_t> dump;
	for (uint32_t i = 0; i < n; i++)
		dump.push_back(read8(addr + i));
	fflush(stdout);
	for (uint32_t i = 0; i < n; i += 16)
	{
		fprintf(stderr, "%08x:", addr + i);
		for (uint32_t j = i; j < n && j < i + 16; j++)
			fprintf(stderr, " %02x", dump[j]);
		fprintf(stderr, "\n");
	}
}