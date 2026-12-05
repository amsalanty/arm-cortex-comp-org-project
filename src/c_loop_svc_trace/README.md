# Member C: CPU state, fetch loop, console SVCs and tracing

Files that belong to this part:

| File | Where | State |
|---|---|---|
| `cpu.h`, `cpu.cpp` (`cpu`, `reset`, `step`) | `src/` | committed |
| `memory.h`, `memory.cpp` | `src/` | committed |
| `fault.h`, `fault.cpp` | `src/` | committed |
| `loader.h`, `loader.cpp` | `src/` | committed |
| `main.cpp` | `src/` | committed |
| `svc.h`, `trace.h` | `src/` | committed |
| `svc.cpp` (`svc`) | `src/c_loop_svc_trace/` | skeleton only |
| `trace.cpp` (`trace_open`, `trace_step`) | `src/c_loop_svc_trace/` | skeleton only |
| test script | `tests/run_tests.sh` | skeleton only |

The Makefile compiles only `src/*.cpp` for now; code placed in this folder needs the Makefile
to also compile `src/*/*.cpp` and to search `src/` for headers.

## RAND (SVC 0x32)

- xorshift32: `x ^= x << 13; x ^= x >> 17; x ^= x << 5;` on a `uint32_t`, returned in r0.
  Nothing else changes.
- The state starts at `--seed` (default 2463534242, refiss's) on the first RAND call and is
  kept between calls.
- `--seed 0`: the handout doesn't say, so we do what refiss does and keep 0. xorshift32 of 0
  is 0, so every RAND then returns 0.
