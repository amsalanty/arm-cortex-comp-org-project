# tests/amr

ALU and branch tests, same layout as the public tests.

Most of them check themselves: if a result is wrong they print `FAIL: check at 0x...`
and exit 1. Find that address in the objdump to see which check failed.

| Test | Covers |
| --- | --- |
| conditions | all 14 condition codes, taken and not taken |
| shifts | shift amounts 0, 1, 31, 32, 33, 255, 256; LSL #0, LSR/ASR #32 |
| adc_sbc | ADC/SBC carry and overflow, 64-bit add/sub, NEG, CMN |
| mov_pc | reading pc, MOV/ADD to pc, jump table |
| bl_bx | BL, BX, BLX, nested calls, recursion, blx lr |
| branch_range | biggest forward/backward offsets for B<cond>, B, BL |
| fault_invstate_blx | blx to an even address |
| cycles_demo | CYCLES extension: cycles for a loop with loads/stores, a BL and a BX; prints 97 on M0 |
| cycles_demo_m0plus | the same program with `--cpu m0plus` (args.txt): prints 86, one less per taken branch |

Run from `reference/course/public-tests`:

    python3 run_tests.py --iss ../../../repo/iss ../../../repo/tests/amr/*/

Rebuild a dump after editing prog.s:

    python3 <package>/tools/build_dump.py tests/amr/shifts/prog.s
