// svc.cpp: the SVC services. Owner: Member C.
//
// Defines int svc(uint32_t n), declared in src/svc.h. n is the SVC instruction's 8-bit
// immediate. Arguments come in r0-r3, results go back in r0 (r0 low, r1 high for 64-bit).
// Return the exit status for EXIT, and -1 for every other service, so step() can write
// EXIT's trace line before the program ends.
//
// CP2:
// - 0x00 EXIT:    the program's exit status from r0.
// - 0x10 PUTCHAR: write the low byte of r0 to stdout.
// - 0x11 PUTS:    write the NUL-terminated string at address r0, no newline added.
// - 0x12 PUTINT:  r0 as a signed decimal, no newline added.
// - 0x13 PUTHEX:  "0x" followed by eight uppercase hex digits of r0.
// - 0x14 GETCHAR: r0 = the next byte from stdin, or -1 at end of input.
// - 0x15 GETINT:  r0 = the next integer from stdin (handout's input parsing rules).
// CP3 (Core): READ and WRITE; return bytes transferred or -9. Their memory writes are not
// added to `writes`, so they do not appear in the trace.
// Extensions (optional): INSTRET 0x30, CYCLES 0x31, RAND 0x32 (uses opt_seed from main.cpp),
// DUMP_REGS 0x40, DUMP_MEM 0x41, TRACE_ON 0x42, TRACE_OFF 0x43.
// Any other number: fault("UNDEFINED").
//
// Strings read memory through read8(), so a bad pointer faults BUS at the SVC's own pc.
