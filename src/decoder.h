#ifndef DECODER_H
#define DECODER_H

#include <cstdint>
#include <string>
#include "cpu.h"
using namespace std;

enum Op
{
	// invalid
	UNDEF,
	// 000xx
	LSL_I, LSR_I, ASR_I, ADD_R, SUB_R, ADD_I3, SUB_I3,
	// 001xx
	MOV_I, CMP_I, ADD_I8, SUB_I8,
	// 010000xxxx
	AND, EOR, LSL_R, LSR_R, ASR_R, ADC, SBC, ROR, TST, NEG, CMP_R, CMN, ORR, MUL, BIC, MVN,
	// 010001xx
	ADD_HI, CMP_HI, MOV_HI, BX, BLX,
	// 01001
	LDR_LIT,
	// 0101xxx
	STR_R, STRH_R, STRB_R, LDRSB_R, LDR_R, LDRH_R, LDRB_R, LDRSH_R,
	// 011xx
	STR_I, LDR_I, STRB_I, LDRB_I,
	// 1000x
	STRH_I, LDRH_I,
	// 1001x
	STR_SP, LDR_SP,
	// 1010x
	ADR, ADD_SPI,
	// 10110000x
	ADD_SP, SUB_SP,
	// 10110010xx
	SXTH, SXTB, UXTH, UXTB,
	// 1011101000
	REV,
	// 1011010, 1011110
	PUSH, POP,
	// 1100x
	STM, LDM,
	// 1101
	BCOND, SVC,
	// 11100
	B,
	// 11110 + 11x1
	BL,
	// 1011111100000000
	NOP
};

struct Inst
{
	Op op = UNDEF;
	uint32_t addr = 0;	// where it was fetched from, so disasm can print branch targets
	int size = 2;		// in bytes
	int rd = 0;		// destination register number
	int rn = 0;		// first source / base register number
	int rm = 0;		// second source / offset register number
	uint32_t imm = 0;	// immediate, already scaled and sign-extended
	int cond = 0;		// condition for BCOND (0 = eq ... 13 = le)
	int list = 0;		// register list: bits 0-7 = r0-r7, bit 14 = lr, bit 15 = pc
	string text;		// objdump's text for real M0 instructions we don't support
};

bool is32(uint16_t h);
Inst decode(uint32_t addr, uint16_t h, uint16_t h2);
string disasm(const Inst& in);
void disassemble(uint32_t start, uint32_t end);
bool exec_mem(Cpu& cpu, const Inst& in);
bool exec_alu_branch(Cpu& c, const Inst& in);  // Part B: ALU and branches; false if not its op

#endif
