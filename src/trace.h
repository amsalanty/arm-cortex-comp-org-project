// trace.h: the --trace writer (foundation plan, step 6). Owner: Member C.
//
// Belongs here:
// - Opening the trace file given by --trace FILE.
// - The declaration of the function that writes one line per retired instruction.
#pragma once
#include <cstdint>

void trace_open(const char* path);
// One line for the instruction just retired; does nothing if --trace wasn't given.
// before[] = the registers before it ran, to find the ones that changed.
void trace_step(uint32_t pc, uint16_t h, uint16_t h2, int size, const uint32_t before[16]);
