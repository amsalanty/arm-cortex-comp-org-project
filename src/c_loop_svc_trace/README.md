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
