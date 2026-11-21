// trace.cpp: the --trace writer. Owner: Member C.
//
// Defines the two functions declared in src/trace.h:
// - trace_open(path): open the file named by --trace. Without --trace, trace_step() writes
//   nothing.
// - trace_step(pc, h, h2, size, before): one line for the instruction that just retired.
//
// Line format (from the public tests' expected.trace files):
//   00000110 b510 sp=2003fff8 [2003fff8]=00000000 [2003fffc]=0000010b NZCV=0000
// - pc as 8 lowercase hex digits.
// - The encoding: h as 4 hex digits, or h then h2 as 8 digits when size is 4 (BL).
// - Each register whose value differs from before[], in the order r0..r12, sp, lr,
//   as r0=0000012c / sp=... / lr=... (pc is never listed).
// - Each entry of `writes`, sorted by address, as [addr]=value with 2, 4 or 8 hex digits for
//   a byte, halfword or word store.
// - NZCV=xxxx, always.
// - A faulting instruction gets no line (fault() exits before step() calls this).
// - SVC EXIT still gets its line: step() traces it before exiting.
//
// Check every line against refiss with its Compare box.
