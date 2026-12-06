#include "svc.h"
#include "cpu.h"
#include "trace.h"
#include "decoder.h"    // dump_mem
#include <cstdio>
#include <string>

static const uint32_t SVC_EBADF = 0xFFFFFFF7u;  // -9 (EBADF): a bad fd for READ/WRITE

// ---- RAND: xorshift32, as refiss does it ----

extern uint32_t opt_seed;          // --seed, parsed in main.cpp

static uint32_t rand_state;
static bool rand_started = false;  // takes opt_seed on the first call, after main has parsed it

// --seed 0 is kept as 0 (refiss does the same), and then every RAND is 0
static uint32_t next_rand() {
    if (!rand_started) {
        rand_state = opt_seed;
        rand_started = true;
    }
    uint32_t x = rand_state;
    x ^= x << 13;   // uint32_t: bits shifted past 31 are dropped
    x ^= x >> 17;
    x ^= x << 5;
    rand_state = x;
    return x;
}

// ---- stdin, with our own push-back (GETINT may have to give back two bytes) ----

static vector<int> pushed;

static int get_byte() {
    if (!pushed.empty()) {
        int b = pushed.back();
        pushed.pop_back();
        return b;
    }
    fflush(stdout);       // show any prompt before waiting for input
    return getchar();     // -1 at the end of the input
}

static void unget_byte(int b) {
    if (b != -1) pushed.push_back(b);
}

static bool is_space(int b) {
    return b == ' ' || (b >= '\t' && b <= '\r');   // space, \t \n \v \f \r
}

// GETINT: skip white space; record optional sign; decimal digits (wrapping mod 2^32); stop at non digit or -1
static uint32_t read_int() {
    int byte = get_byte();
    while (is_space(byte)) byte = get_byte();

    int sign = 0;
    if (byte == '-' || byte == '+') {
        sign = byte;
        byte = get_byte();
    }

    uint32_t value = 0;
    int digits = 0;
    while (byte >= '0' && byte <= '9') {
        value = value * 10 + (byte - '0');
        digits++;
        byte = get_byte();
    }

    unget_byte(byte);                 // the byte after the number belongs to the next read
    if (digits == 0) {
        if (sign) unget_byte(sign);
        return 0;
    }
    return sign == '-' ? 0u - value : value;
}

// ---- the services ----

int svc(uint32_t n) {
    uint32_t* r = cpu.r;

    switch (n) {
        case 0x00:          // EXIT: status from r0
            return r[0] & 0xFF;

        case 0x10:           // PUTCHAR (print char)
            putchar(r[0] & 0xFF);   // prints char from low byte of r[0]
            break;

        case 0x11: {           // PUTS (print string)
            string s;
            for (uint32_t a = r[0]; ; a++) {        // starts at address r[0]
                uint8_t b = read8(a);               // may fault BUS; then nothing is printed
                if (b == 0) break;                // breaks at null terminator
                s += b;          // append char byte to string
            }
            fwrite(s.data(), 1, s.size(), stdout);   // Avoids scanning twice for nulls, prints all characters without formatting like %
            break;
        }

        case 0x12:            // PUTINT: signed decimal
            printf("%d", (int32_t)r[0]);     // convert to signed, prinf decimal format
            break;

        case 0x13:         // PUTHEX: 0x and 8 uppercase hex digits
            printf("0x%08X", (unsigned)r[0]);    // (unsigned) because printf may require X be a different size
            break;

        case 0x14: {           // GETCHAR: one byte, or -1 at end of input
            int b = get_byte();     // reads exactly one byte from input after waiting for user to type & press Enter
            r[0] = (b == -1) ? 0xFFFFFFFFu : (uint32_t)b;
            break;
        }

        case 0x15:            // GETINT
            r[0] = read_int();  // reads a decimal integer from input, returns 0 if no digits were read
            break;

        case 0x22: {            // READ bytes (fd=r0, buf=r1, count=r2) -> # of bytes read
            if (r[0] != 0) {    // stdin only, otherwise r[0] = -9 (bad file desc)
                r[0] = SVC_EBADF;
                break;
            }

            uint32_t buf = r[1], count = r[2], k = 0;

            for (; k < count; ++k) {
                int b = get_byte();
                if (b == -1) break;
                write8(buf + k, (uint32_t)b);        // RAM only, may fault BUS
            }
            
            r[0] = k;
            break;
        }

        case 0x23: {                                 // WRITE bytes (fd=r0, buf=r1, count=r2) -> # of bytes written
            if (r[0] != 1 && r[0] != 2) { r[0] = SVC_EBADF; break; }  // stdout or stderr only otherwise r[0] = -9
            
            string s;
            for (uint32_t i = 0; i < r[2]; i++) {
                s += (char)read8(r[1] + i);          // read all first: a BUS fault prints nothing
            }

            fwrite(s.data(), 1, s.size(), r[0] == 1 ? stdout : stderr);
            fflush(r[0] == 1 ? stdout : stderr);
            r[0] = r[2];
            break;
        }

        case 0x30: {                                 // INSTRET: 64-bit count, this SVC included
            uint64_t count = cpu.instret + 1;        // step() counts the SVC after it returns
            r[0] = (uint32_t)count;
            r[1] = (uint32_t)(count >> 32);
            break;
        }

        case 0x31: {                                 // CYCLES: 64-bit count, this SVC included
            uint64_t count = cpu.cycles + 1;         // step() adds the SVC's 1 after it returns
            r[0] = (uint32_t)count;
            r[1] = (uint32_t)(count >> 32);
            break;
        }

        case 0x32:            // RAND: next xorshift32 value in r0, nothing else changes
            r[0] = next_rand();
            break;

        case 0x40:            // DUMP_REGS, to stderr
            fflush(stdout);
            fprintf(stderr, "r0=%08x r1=%08x r2=%08x r3=%08x r4=%08x r5=%08x r6=%08x r7=%08x "
                            "r8=%08x r9=%08x r10=%08x r11=%08x r12=%08x sp=%08x lr=%08x pc=%08x "
                            "NZCV=%d%d%d%d\n",
                            (unsigned)r[0], (unsigned)r[1], (unsigned)r[2], (unsigned)r[3],
                            (unsigned)r[4], (unsigned)r[5], (unsigned)r[6], (unsigned)r[7],
                            (unsigned)r[8], (unsigned)r[9], (unsigned)r[10], (unsigned)r[11],
                            (unsigned)r[12], (unsigned)r[13], (unsigned)r[14], (unsigned)r[15],
                            cpu.n, cpu.z, cpu.c, cpu.v
                    );
            break;

        case 0x41:            // DUMP_MEM(addr=r0, n=r1), to stderr
            dump_mem(r[0], r[1]);
            break;

        case 0x42:            // TRACE_ON: this SVC is traced
            trace_enable(true);
            break;

        case 0x43:            // TRACE_OFF: this SVC is not
            trace_enable(false);
            break;

        default:             // no such service
            fault("UNDEFINED");
    }
    return -1;
}
