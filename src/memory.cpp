// memory.cpp: ROM and RAM storage and the read/write functions declared in memory.h
// (foundation plan, step 3). Owner: Member C.
//
// - Every check (alignment, then the memory map) runs before anything is read or changed,
//   and raises UNALIGNED or BUS through fault() (fault.h).
// - Writes are not logged here: Ammar's store() in memops.cpp adds to `writes` after a
//   write returns.
#include "memory.h"
#include "fault.h"
#include <cstring>

// ---- Part 1: storage and the address helper ----

static uint8_t rom[ROM_SIZE];
static uint8_t ram[RAM_SIZE];

// Address -> pointer to that byte, or nullptr if it is in neither region.
// Unsigned subtraction wraps, so one compare per region covers both ends.
static uint8_t* byte_at(uint32_t addr) {
    if (addr - ROM_BASE < ROM_SIZE) return &rom[addr - ROM_BASE];
    if (addr - RAM_BASE < RAM_SIZE) return &ram[addr - RAM_BASE];
    return nullptr;
}

// Same, but RAM only: ROM is read-only to the program.
static uint8_t* ram_byte_at(uint32_t addr) {
    if (addr - RAM_BASE < RAM_SIZE) return &ram[addr - RAM_BASE];
    return nullptr;
}

// Checking only the first byte is enough for aligned accesses: every region base and size
// is a multiple of 4, so an aligned 2- or 4-byte access can never straddle a region's end.

// ---- Part 2: reads (little-endian, zero-extended) ----

uint32_t read8(uint32_t addr) {
    uint8_t* p = byte_at(addr);
    if (!p) fault("BUS");
    return p[0];
}

uint32_t read16(uint32_t addr) {
    if (addr & 1) fault("UNALIGNED");
    uint8_t* p = byte_at(addr);
    if (!p) fault("BUS");
    return p[0] | (uint32_t)p[1] << 8;
}

uint32_t read32(uint32_t addr) {
    if (addr & 3) fault("UNALIGNED");
    uint8_t* p = byte_at(addr);
    if (!p) fault("BUS");
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

// ---- Part 3: writes (RAM only) ----

void write8(uint32_t addr, uint32_t v) {
    uint8_t* p = ram_byte_at(addr);
    if (!p) fault("BUS");
    p[0] = v & 0xFF;
}

void write16(uint32_t addr, uint32_t v) {
    if (addr & 1) fault("UNALIGNED");
    uint8_t* p = ram_byte_at(addr);
    if (!p) fault("BUS");
    p[0] = v & 0xFF;
    p[1] = (v >> 8) & 0xFF;
}

void write32(uint32_t addr, uint32_t v) {
    if (addr & 3) fault("UNALIGNED");
    uint8_t* p = ram_byte_at(addr);
    if (!p) fault("BUS");
    p[0] = v & 0xFF;
    p[1] = (v >> 8) & 0xFF;
    p[2] = (v >> 16) & 0xFF;
    p[3] = (v >> 24) & 0xFF;
}

// ---- Part 4: instruction fetch and the raw peek for --disasm ----

uint16_t fetch16(uint32_t pc) {
    return (uint16_t)read16(pc);
}

// Never faults. An unmapped byte reads as 0, so an odd address on the last byte of a region
// (e.g. 0x2003FFFF) never reads past the end of the array.
uint16_t peek16(uint32_t addr) {
    uint8_t* lo = byte_at(addr);
    uint8_t* hi = byte_at(addr + 1);
    return (lo ? lo[0] : 0) | (hi ? hi[0] : 0) << 8;
}

// ---- Part 5: loading and reset ----

// The loader is the only thing allowed to fill ROM; initialised .data goes into RAM.
bool load_byte(uint32_t addr, uint8_t value) {
    uint8_t* p = byte_at(addr);
    if (!p) return false;
    *p = value;
    return true;
}

void mem_reset() {
    memset(rom, 0, sizeof rom);
    memset(ram, 0, sizeof ram);
}
