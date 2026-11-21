# Member B: ALU, condition flags and control flow

Files that belong to this part:

| File | Where | State |
|---|---|---|
| `alu.h` (AddWithCarry, shifts with carry, condition check) | `src/b_alu_branches/` | skeleton only |
| `alu.cpp` (data processing and flags) | `src/b_alu_branches/` | skeleton only |
| `branches.cpp` (B<cond>, B, BL, BX, BLX) | `src/b_alu_branches/` | skeleton only |

Both .cpp files together define `exec_alu_branch(Cpu&, const Inst&)`, declared in
`src/decoder.h` and called by `step()`; it returns false for ops that are not Member B's.

The Makefile compiles only `src/*.cpp` for now; code placed in this folder needs the Makefile
to also compile `src/*/*.cpp` and to search `src/` for headers.
