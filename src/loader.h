#pragma once
#include <cstdint>

// Where .text was loaded, for --disasm: its bytes are [text_start, text_end).
// Both stay 0 if the dump has no .text section.
extern uint32_t text_start, text_end;


// Reads a `readelf -x` dump and stores every byte with load_byte().
void load_program(const char* path);
