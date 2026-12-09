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
- Decoder and disassembler in src/a_loads_stores/decoder.cpp (decode, disasm, disassemble), Op enum and Inst struct in src/decoder.h
- M0 instructions outside the subset decode as UNDEF but still print objdump's name in --disasm
- Loads and stores in src/memops.cpp: LDR, LDRB, LDRH, LDRSB, LDRSH, STR, STRB, STRH in every addressing mode (register + immediate, register + register, sp + immediate, pc-relative), and ADR
- PUSH, POP (POP {pc} as a branch, INVSTATE on an even target), LDM, STM
- Memory write logging for the trace

**Amr Said**
- ALU helpers named after the ARMv6-M pseudocode: AddWithCarry, and LSL/LSR/ASR/ROR with carry out (shift by 0, 32 and over 32 handled separately)
- Data processing: MOV, MVN, ADD, ADC, SUB, SBC, RSB (NEG), MUL, AND, ORR, EOR, BIC, TST, CMP, CMN, LSL, LSR, ASR, ROR, and the high-register and sp forms of ADD, MOV and CMP
- APSR NZCV updates: carry as "no borrow" on subtraction, signed overflow, and flags left unchanged by high-register ADD/MOV and sp arithmetic; MOV or ADD to pc acts as a branch
- Condition check (ConditionPassed) and B<cond>, B, BL, BX and BLX, with INVSTATE on an even BX/BLX target (src/b_alu_branches/)
- Member B tests in tests/amr: condition codes, shifts, ADC/SBC carry chains, MOV pc, BL/BX calls, branch range and BLX INVSTATE

**Aya Noaman**
- CPU in cpu.h/cpu.cpp, reset & fetch-decode-execute loop
- Memory structure in memory.h/memory.cpp, read/write/peek functions
- SVC implementation in svc.h/svc.cpp

## CP3

**Ammar ElSalanty**
- SXTB, SXTH, UXTB, UXTH and REV in src/memops.cpp
- tests/ammar: LDM with the base in the list, signed vs unsigned byte/halfword loads, extends and REV, and an unaligned LDRH fault

**Amr Said**
- I accidentally completed Milestone 3 features during milestone 2

**Aya Noaman**
- Completed the remaining SVC functions

## Final

**Ammar ElSalanty**
- DUMP_MEM (SVC 0x41): dump_mem in src/memops.cpp, hooked into svc.cpp, same output format as refiss
- mem_cycles in src/memops.cpp: the extra cycle per data access for loads and stores, and one per register for PUSH, POP, LDM and STM
- Thumb versions of the four comparison programs (strlen, bubble sort, recursive fib, 64-bit sum) with their dumps and counts in compare/thumb
- Beat GCC bonus: hand-written popcount32 in bonus/popcount, fewer instructions than GCC -O2 on every input and 6 bytes smaller
- Individual reflection in reflections/


**Aya Noaman**
- Completed the 4 individual thumb tests
- Translated the 4 required programs from thumb to RV32I and C