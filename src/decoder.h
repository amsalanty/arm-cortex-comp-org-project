#ifndef DECODER_H
#define DECODER_H

#include <cstdint>
#include <string>
#include "cpu.h"
using namespace std;

// don't reorder, decode and disasm do math on these (e.g. AND + opcode)
enum Op
{
	UNDEF,
	LSL_I, LSR_I, ASR_I, ADD_R, SUB_R, ADD_I3, SUB_I3,
	MOV_I, CMP_I, ADD_I8, SUB_I8,
	AND, EOR, LSL_R, LSR_R, ASR_R, ADC, SBC, ROR, TST, NEG, CMP_R, CMN, ORR, MUL, BIC, MVN,
	ADD_HI, CMP_HI, MOV_HI, BX, BLX,
	LDR_LIT,
	STR_R, STRH_R, STRB_R, LDRSB_R, LDR_R, LDRH_R, LDRB_R, LDRSH_R,
	STR_I, LDR_I, STRB_I, LDRB_I,
	STRH_I, LDRH_I,
	STR_SP, LDR_SP,
	ADR, ADD_SPI,
	ADD_SP, SUB_SP,
	SXTH, SXTB, UXTH, UXTB,
	REV,
	PUSH, POP,
	STM, LDM,
	BCOND, SVC,
	B,
	BL,
	NOP
};

struct Inst
{
	Op op = UNDEF;
	uint32_t addr = 0;
	int size = 2;		// 4 only for bl
	int rd = 0;
	int rn = 0;			// base reg for loads/stores
	int rm = 0;
	uint32_t imm = 0;	// already scaled and sign extended
	int cond = 0;
	int list = 0;		// bit 14 = lr, bit 15 = pc
	string text;		// objdump text for M0 instructions we don't run
};

bool is32(uint16_t h);
Inst decode(uint32_t addr, uint16_t h, uint16_t h2);
string disasm(const Inst& in);
void disassemble(uint32_t start, uint32_t end);
bool exec_mem(Cpu& cpu, const Inst& in);
void dump_mem(uint32_t addr, uint32_t n);
int mem_cycles(const Inst& in);
bool exec_alu_branch(Cpu& c, const Inst& in);

#endif
