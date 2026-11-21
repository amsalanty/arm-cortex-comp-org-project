// fault.h: the one fault mechanism everyone uses (foundation plan, shared piece 5).
// Owner: Member C; agreed by all three.
//
// Fault kinds: "UNDEFINED", "UNALIGNED", "BUS", "INVSTATE".
//
// Rules (handout section 6 and the plan):
// - Output: FAULT <type> at pc=0x%08x on stderr, exit status 255.
// - A faulting instruction gets no trace line: fault() exits before the loop writes one.
#pragma once
#include <cstdint> 


extern uint32_t fault_pc;
[[noreturn]] void fault(const char* type);  // prints FAULT <type> at pc=... and exits 255
