# Comparison study: team measurements

Thumb (Cortex-M0) against RV32I for the four study functions, each hand-written and compiled from C. Counts run from the function's first instruction through its return, nested calls included; the caller, I/O and exit are excluded. Code size is the function's own bytes. Cycles and CPI use the course cycle model; RV32I has no cycle model here (RARS counts instructions only).

| program | version | code size (bytes) | instructions | cycles m0 | cycles m0+ | CPI m0 | CPI m0+ |
|---|---|--:|--:|--:|--:|--:|--:|
| strlen ("hello world") | Thumb, hand-written | 14 | 51 | 87 | 75 | 1.706 | 1.471 |
|  | RV32I, hand-written | 28 | 51 | – | – | – | – |
|  | Thumb, C -O2 | 20 | 50 | 84 | 73 | 1.680 | 1.460 |
|  | RV32I, C -O2 | 40 | 49 | – | – | – | – |
| bubble sort (20 words) | Thumb, hand-written | 40 | 1,611 | 2,757 | 2,464 | 1.711 | 1.529 |
|  | RV32I, hand-written | 60 | 1,209 | – | – | – | – |
|  | Thumb, C -O2 | 52 | 1,595 | 2,740 | 2,449 | 1.718 | 1.535 |
|  | RV32I, C -O2 | 68 | 1,192 | – | – | – | – |
| recursive fib(15) | Thumb, hand-written | 28 | 13,807 | 31,559 | 26,627 | 2.286 | 1.929 |
|  | RV32I, hand-written | 80 | 22,681 | – | – | – | – |
|  | Thumb, C -O2 | 44 | 16,574 | 34,856 | 32,130 | 2.103 | 1.939 |
|  | RV32I, C -O2 | 120 | 21,024 | – | – | – | – |
| sum of sixteen 64-bit integers | Thumb, hand-written | 24 | 87 | 155 | 139 | 1.782 | 1.598 |
|  | RV32I, hand-written | 56 | 149 | – | – | – | – |
|  | Thumb, C -O2 | 34 | 89 | 159 | 143 | 1.787 | 1.607 |
|  | RV32I, C -O2 | 76 | 151 | – | – | – | – |

All sixteen runs print the expected result: 11; the sorted list; 610; 0x32222230 0xD3043774.

## Hand-written RV32I ÷ hand-written Thumb

| program | code size | instructions | difference |
|---|--:|--:|--:|
| strlen ("hello world") | 2.00× | 1.00× | +0 |
| bubble sort (20 words) | 1.50× | 0.75× | -402 |
| recursive fib(15) | 2.86× | 1.64× | +8,874 |
| sum of sixteen 64-bit integers | 2.33× | 1.71× | +62 |

## Where the hand-written Thumb cycles go (m0)

| program | instructions | + data accesses | + taken-branch refills (×2) | + BL | = cycles m0 |
|---|--:|--:|--:|--:|--:|
| strlen ("hello world") | 51 | 12 | 12 | 0 | 87 |
| bubble sort (20 words) | 1,611 | 560 | 293 | 0 | 2,757 |
| recursive fib(15) | 13,807 | 5,916 | 4,932 | 1,972 | 31,559 |
| sum of sixteen 64-bit integers | 87 | 36 | 16 | 0 | 155 |

On m0+ each refill costs 1 instead of 2, which is the whole difference between the two cycle columns.

## Per-iteration counts behind the three largest differences

| program | Thumb | RV32I |
|---|---|---|
| fib | 11 per recursive call, 3 per base case (986 and 987 of them) | 20 and 3 |
| sum64 | 5 per loop iteration (16 iterations) | 9 |
| bubble | 7 per inner step, 9 with a swap (190 steps, 89 swaps) | 5, and 7 with a swap |

## How the numbers were measured

- **Thumb instructions:** our `iss --trace`, counting the lines from the function's entry to the line before the caller's return address.
- **Thumb cycles:** the course model applied to each traced instruction: 1 + data accesses + 2 (m0) or 1 (m0+) per taken branch + 1 for BL; SVC = 1. This matches the refiss numbers in `thumb/results.md` in all eight hand-written cells.
- **RV32I instructions:** RARS 1.6 `ic`. Function only = ic(program) − ic(same program without the top-level `call` line) − 2, because `call` assembles to auipc + jalr (checked from the .text word count).
- **Code size:** hand-written: the function alone assembled to an object (`arm-none-eabi-as`, `riscv64-unknown-elf-as -march=rv32i`), .text size. C: the function's symbol size.
- **Compilers:** arm-none-eabi-gcc (15:10.3-2021.07-4) 10.3.1 20210621 (release) and riscv64-unknown-elf-gcc () 10.2.0 (`-march=rv32i -mabi=ilp32`), flags `-O2 -ffreestanding -fno-builtin -fno-stack-protector` (+ `-mcpu=cortex-m0 -mthumb`). BUILDING.md's reference compiler is GCC 13.2 on Compiler Explorer; the C rows may differ slightly there.
- **RARS adaptations, directives only:** GCC's `.set .LANCHOR0, . + 0` became a label, `.section/.type/.size/.file/.ident` lines were dropped, and `_start` was renamed `main` and run with `sm`.
- Measured on `main` at 4a8fa63 2026-12-09.

## Changes needed for the RV32I files to run in RARS

These were applied only to the measured copies; the committed files are unchanged.

- `RV32I/bubble.s`: `.global main` with no `main:` label, so RARS will not assemble it. Measured without that line.
- `RV32I/fib.s`: `li sp, 0x20040000` is outside RARS's memory and faults at the first `sw` (0x2003fff8). Measured without that line; RARS sets sp itself.
- `RV32I/sum64.s`: RARS ignores `.quad`, so the array is empty and the program prints 0x00000000 0x00000000. Measured with `.dword`. The instruction count does not depend on the data.
