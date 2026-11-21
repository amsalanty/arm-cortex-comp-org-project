// svc.h: SVC services (console and exit). Owner: Member C.
//
// Belongs here:
// - The declaration of the SVC handler the loop calls for the SVC op.
// - The service numbers.
//
// Rules (handout section 7):
// - The service number is the SVC instruction's 8-bit immediate.
// - Arguments in r0-r3; result in r0 (r0/r1 for 64-bit results).
// - CP2: EXIT (0x00) and 0x10-0x15. The rest of Core at CP3.
//   CYCLES, RAND, DUMP_MEM, TRACE_ON/OFF are extensions.
#pragma once
#include <cstdint>

// Runs SVC service n. Returns -1, or the exit status (0-252) for EXIT, so the loop can
// write EXIT's trace line before the program ends.
int svc(uint32_t n);
