# Contributions

## CP1

**Ammar ElSalanty**
- Decoder and disassembler (--disasm) for all 43 instructions
- Q1 Thumb program (programs/q1.s, q1.dump)

**Amr Said**
- Q3 Thumb program: unsigned 32-bit division by shift-and-subtract, printing quotient and remainder (programs/Q3.s, Q3.dump)

**Aya Noaman**
- Q2 Tumb program (programs/Q2.s, Q2.dump)

## CP2

**Ammar ElSalanty**
- LDR/STR (all word addressing modes), ADR, PUSH, POP
- Memory write logging for the trace

**Amr Said**
- ALU helpers named after the ARMv6-M pseudocode: AddWithCarry, and LSL/LSR/ASR/ROR with carry out (shift by 0, 32 and over 32 handled separately)
- Data processing: MOV, MVN, ADD, ADC, SUB, SBC, RSB (NEG), MUL, AND, ORR, EOR, BIC, TST, CMP, CMN, LSL, LSR, ASR, ROR, and the high-register and sp forms of ADD, MOV and CMP
- APSR NZCV updates: carry as "no borrow" on subtraction, signed overflow, and flags left unchanged by high-register ADD/MOV and sp arithmetic; MOV or ADD to pc acts as a branch
- Condition check (ConditionPassed) and B<cond>, B, BL, BX and BLX, with INVSTATE on an even BX/BLX target (src/b_alu_branches/)
- Member B tests in tests/amr: condition codes, shifts, ADC/SBC carry chains, MOV pc, BL/BX calls, branch range and BLX INVSTATE

**Aya Noaman**
- 
