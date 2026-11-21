// main.cpp: the command line (handout section 7). Owner: Member C.
//
//   iss [--disasm] [--trace FILE] [--max-instr N] [--seed N] [--cpu m0|m0plus] PROGRAM
//
// - --disasm: one objdump-style line per .text instruction, then exit 0.
// - Exit codes: 0-252 program EXIT; 253 load error; 254 instruction limit; 255 fault.

#include "cpu.h"
#include "decoder.h"
#include "loader.h"
#include "trace.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Options other parts read later: SVC RAND uses the seed, cycle counting the CPU model.
uint32_t opt_seed = 2463534242u;  // refiss's default seed
bool opt_m0plus = false;          // --cpu m0 (the default) or m0plus

[[noreturn]] static void usage(const char* prog) {
    fprintf(stderr, "usage: %s [--disasm] [--trace FILE] [--max-instr N] [--seed N] "
                    "[--cpu m0|m0plus] PROGRAM\n", prog);
    exit(2);
}

// The whole string as a decimal number, or a usage error.
static unsigned long long number(const char* s, const char* prog) {
    char* end;
    unsigned long long v = strtoull(s, &end, 10);
    if (*s < '0' || *s > '9' || *end != '\0') usage(prog);
    return v;
}

int main(int argc, char** argv) {
    bool disasm = false;
    const char* trace_path = nullptr;
    const char* program = nullptr;
    unsigned long long max_instr = 100000000ull;  // the grader's limit

    for (int i = 1; i < argc; i++) {
        const char* a = argv[i];
        bool has_value = i + 1 < argc;            // is there a word after this one?

        if (strcmp(a, "--disasm") == 0) disasm = true;
        else if (strcmp(a, "--trace") == 0 && has_value) trace_path = argv[++i];
        else if (strcmp(a, "--max-instr") == 0 && has_value) max_instr = number(argv[++i], argv[0]);
        else if (strcmp(a, "--seed") == 0 && has_value) opt_seed = (uint32_t)number(argv[++i], argv[0]);
        else if (strcmp(a, "--cpu") == 0 && has_value) {
            const char* model = argv[++i];
            if (strcmp(model, "m0") == 0) opt_m0plus = false;
            else if (strcmp(model, "m0plus") == 0) opt_m0plus = true;
            else usage(argv[0]);
        }
        else if (a[0] == '-' || program) usage(argv[0]);  // unknown option, or a second PROGRAM
        else program = a;
    }
    if (!program) usage(argv[0]);

    load_program(program);  // exits 253 on a load error

    if (disasm) {
        disassemble(text_start, text_end);
        return 0;
    }

    if (trace_path) trace_open(trace_path);
    reset();  // may fault INVSTATE (exit 255)

    for (;;) {
        if (cpu.instret >= max_instr) {
            fflush(stdout);
            fprintf(stderr, "LIMIT at pc=0x%08x\n", (unsigned)cpu.r[15]);
            exit(254);
        }
        step();  // one instruction; SVC EXIT and faults end the program from inside
    }
}