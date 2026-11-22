#pragma once
#include <cstdint> 


// Fault kinds: "UNDEFINED", "UNALIGNED", "BUS", "INVSTATE".
extern uint32_t fault_pc;
[[noreturn]] void fault(const char* type);  // prints FAULT <type> at pc=... and exits 255
