# Member A: memory instructions, loads/stores and stack operations

Files that belong to this part:

| File | Where | State |
|---|---|---|
| `decoder.h` | `src/decoder.h` | committed |
| `memops.cpp` (`exec_mem`) | `src/memops.cpp` | committed |
| `decoder.cpp` (`decode`, `is32`, `disasm`, `disassemble`) | `src/a_loads_stores/decoder.cpp` | skeleton only |

Scope (handout section 2):
- LDR and STR in every CP2 addressing mode: register + immediate, register + register,
  sp-relative, and pc-relative literal loads (pc read as Align(address + 4, 4)).
- ADR: Align(pc + 4, 4) + (imm8 << 2), without reading memory.
- PUSH and POP: lowest-numbered register at the lowest address, sp stays 4-byte aligned,
  POP {pc} acts as a branch (bit 0 must be 1, else INVSTATE, checked before pc changes).
- Memory write logging: every store adds {addr, size, value} to `writes`, which the trace
  prints sorted by address.

The Makefile compiles only `src/*.cpp` for now; code placed in this folder needs the Makefile
to also compile `src/*/*.cpp` and to search `src/` for headers.
