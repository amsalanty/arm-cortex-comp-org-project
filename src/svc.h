#pragma once
#include <cstdint>

// Runs SVC service n. Returns -1, or the exit status (0-252) for EXIT, so the loop can
// write EXIT's trace line before the program ends.
int svc(uint32_t n);
