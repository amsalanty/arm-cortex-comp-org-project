#include "decoder.h"
using namespace std;

vector<MemWrite> instruction_writes;

// logging happens here and not in write32/16/8 because svc READ also writes memory and those writes aren't supposed to show up in the trace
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

// false means not ours, step() tries exec_alu_branch next
bool exec_mem(Cpu& cpu, const Inst& in)
{
	uint32_t* reg = cpu.r;
	uint32_t pc = reg[15] + 4;
	switch (in.op)
	{
		case LDR_LIT:	// Align(pc, 4) like the manual
			reg[in.rd] = read32((pc & ~3u) + in.imm);
			break;
		case ADR:
			reg[in.rd] = (pc & ~3u) + in.imm;
			break;
		case STR_R:
			store(reg[in.rn] + reg[in.rm], 4, reg[in.rd]);
			break;
		case STRH_R:
			store(reg[in.rn] + reg[in.rm], 2, reg[in.rd] & 0xffff);
			break;
		case STRB_R:
			store(reg[in.rn] + reg[in.rm], 1, reg[in.rd] & 0xff);
			break;
		case LDR_R:
			reg[in.rd] = read32(reg[in.rn] + reg[in.rm]);
			break;
		case LDRH_R:
			reg[in.rd] = read16(reg[in.rn] + reg[in.rm]);
			break;
		case LDRB_R:
			reg[in.rd] = read8(reg[in.rn] + reg[in.rm]);
			break;
		case LDRSH_R:	// the casts do the sign extension
			reg[in.rd] = (int16_t)read16(reg[in.rn] + reg[in.rm]);
			break;
		case LDRSB_R:
			reg[in.rd] = (int8_t)read8(reg[in.rn] + reg[in.rm]);
			break;
		case STR_I:
			store(reg[in.rn] + in.imm, 4, reg[in.rd]);
			break;
		case STRH_I:
			store(reg[in.rn] + in.imm, 2, reg[in.rd] & 0xffff);
			break;
		case STRB_I:
			store(reg[in.rn] + in.imm, 1, reg[in.rd] & 0xff);
			break;
		case LDR_I:
			reg[in.rd] = read32(reg[in.rn] + in.imm);
			break;
		case LDRH_I:
			reg[in.rd] = read16(reg[in.rn] + in.imm);
			break;
		case LDRB_I:
			reg[in.rd] = read8(reg[in.rn] + in.imm);
			break;
		case STR_SP:
			store(reg[13] + in.imm, 4, reg[in.rd]);
			break;
		case LDR_SP:
			reg[in.rd] = read32(reg[13] + in.imm);
			break;
		case PUSH:
		{
			// lowest reg at the lowest address, so drop sp first and fill upwards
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
				// has to fault before pc changes so FAULT reports the pop's own address
				if (!(new_pc & 1))
					fault("INVSTATE");
				reg[15] = new_pc & ~1u;
				cpu.branched = true;
			}
			break;
		}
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
			// base in the list keeps the loaded value, no writeback
			if (!(in.list >> in.rn & 1))
				reg[in.rn] = addr;
			break;
		}
		default:
			return false;
	}
	return true;
}
