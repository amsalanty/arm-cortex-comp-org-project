// loader.cpp: the readelf -x dump loader (foundation plan, step 3). Owner: Member C.
//
// Input format (handout section 7):
// - The program is a `readelf -x` section dump.
// - Use only lines starting with 0x (after leading spaces): an address, then up to four
//   groups of hex bytes. Ignore the ASCII column at the end of the line.
// - Bytes are stored in the order they appear (the dump is already little-endian byte order).
// - A byte outside ROM/RAM is a load error: exit 253.
#include "loader.h"
#include "memory.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
using namespace std;

uint32_t text_start = 0, text_end = 0;

// readelf prints the data as 4 groups of 8 hex digits, each followed by a space, and pads
// short lines with spaces, so the data is always the 36 characters after the address.
// Reading only that field means the ASCII column is never parsed, even when it looks like
// hex (a last line holding the bytes 31 32 33 34 shows "1234" there).
static const size_t DATA_WIDTH = 36;

[[noreturn]] static void load_error(const string& why) {
    fprintf(stderr, "load error: %s\n", why.c_str());
    exit(253);
}

// One hex character -> 0..15, or -1 if it isn't hex.
static int hex_digit(char ch) {
    if (ch >= '0' && ch <= '9') return ch - '0';
    if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
    if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
    return -1;
}

void load_program(const char* path) {
    ifstream in(path);
    if (!in) load_error(string("cannot open ") + path);

    
    mem_reset();
    const string header = "Hex dump of section '";
    string line, section;
    bool have_text = false;


    while (getline(in, line)) {
        // Section header: remember the name, so .text bytes can be tracked for --disasm.
        size_t h = line.find(header);
        if (h != string::npos) {
            size_t start = h + header.size();
            section = line.substr(start, line.find('\'', start) - start);
            continue;
        }

        // Only lines whose first non-space characters are 0x hold data.
        size_t i = line.find_first_not_of(" \t");
        if (i == string::npos || line.compare(i, 2, "0x") != 0) continue;

        // The address: the hex digits right after 0x.
        size_t k = i + 2;
        uint32_t addr = 0;
        while (k < line.size() && hex_digit(line[k]) >= 0) addr = addr << 4 | hex_digit(line[k++]);
        if (k == i + 2) load_error("no address on line: " + line);

        // The data field, split into its groups; each group is pairs of hex digits.
        istringstream groups(line.substr(min(k + 1, line.size()), DATA_WIDTH));
        string g;
        while (groups >> g) {
            if (g.size() % 2) load_error("odd number of hex digits in " + g);
            for (size_t j = 0; j < g.size(); j += 2) {
                int hi = hex_digit(g[j]), lo = hex_digit(g[j + 1]);
                if (hi < 0 || lo < 0) load_error("bad hex " + g);
                if (!load_byte(addr, hi << 4 | lo)) {
                    char msg[64];
                    snprintf(msg, sizeof msg, "byte at 0x%08x is outside ROM/RAM", (unsigned)addr);
                    load_error(msg);
                }
                if (section == ".text") {
                    if (!have_text) { text_start = addr; have_text = true; }
                    text_end = addr + 1;
                }
                addr++;
            }
        }
    }
}