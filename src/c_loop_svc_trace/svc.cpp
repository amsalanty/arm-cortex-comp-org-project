// svc.cpp: the SVC service implementations. Owner: Member C.
//
// Matches refiss v1.1 (reference/course/refiss):
// - Results go in r0 (r0/r1 for 64-bit results). Output goes to stdout unless noted.
// - A fault inside a service (e.g. PUTS from an unmapped address) is reported at the SVC's
//   pc, prints nothing, and the SVC gets no trace line.
// - Memory a service writes (READ) is not added to `writes`, so it never shows in the trace.
// - Not yet: the extensions CYCLES 0x31, RAND 0x32, DUMP_MEM 0x41.
#include "svc.h"
#include "cpu.h"
#include "trace.h"
#include <cstdio>
#include <string>

static const uint32_t SVC_EBADF = 0xFFFFFFF7u;  // -9 (EBADF): a bad fd for READ/WRITE

// ---- stdin, with our own push-back (GETINT may have to give back two bytes) ----

static vector<int> pushed;

static int get_byte() {
    if (!pushed.empty()) {
        int b = pushed.back();
        pushed.pop_back();
        return b;
    }
    fflush(stdout);       // show any prompt before waiting for input
    return getchar();     // EOF (-1) at the end of the input
}

static void unget_byte(int b) {
    if (b != EOF) pushed.push_back(b);
}

static bool is_space(int b) {
    return b == ' ' || (b >= '\t' && b <= '\r');   // space, \t \n \v \f \r
}

// GETINT: skip white space, an optional sign, then decimal digits (wrapping mod 2^32).
// With no digits, nothing after the white space is used up and the result is 0.
static uint32_t read_int() {
    int b = get_byte();
    while (is_space(b)) b = get_byte();

    int sign = 0;
    if (b == '-' || b == '+') {
        sign = b;
        b = get_byte();
    }
    uint32_t v = 0;
    int digits = 0;
    while (b >= '0' && b <= '9') {
        v = v * 10 + (b - '0');
        digits++;
        b = get_byte();
    }
    unget_byte(b);                 // the byte after the number belongs to the next read
    if (digits == 0) {
        if (sign) unget_byte(sign);
        return 0;
    }
    return sign == '-' ? 0u - v : v;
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
            r[0] = (b == EOF) ? 0xFFFFFFFFu : (uint32_t)b;
            break;

/////////////////////////////////////////////  NOT DONE
        }

        case 0x15:                                   // GETINT
            r[0] = read_int();
            break;

        case 0x22: {                                 // READ(fd=r0, buf=r1, count=r2) -> bytes read
            if (r[0] != 0) { r[0] = SVC_EBADF; break; } // stdin only
            uint32_t buf = r[1], count = r[2], k = 0;
            while (k < count) {
                int b = get_byte();
                if (b == EOF) break;
                write8(buf + k, (uint32_t)b);        // RAM only, may fault BUS; not logged
                k++;
            }
            r[0] = k;
            break;
        }

        case 0x23: {                                 // WRITE(fd=r0, buf=r1, count=r2) -> count
            if (r[0] != 1 && r[0] != 2) { r[0] = SVC_EBADF; break; }  // stdout or stderr only
            string s;
            for (uint32_t i = 0; i < r[2]; i++) {
                s += (char)read8(r[1] + i);          // read all first: a BUS fault prints nothing
            }
            fwrite(s.data(), 1, s.size(), r[0] == 1 ? stdout : stderr);
            r[0] = r[2];
            break;
        }

        case 0x30: {                                 // INSTRET: 64-bit count, this SVC included
            uint64_t count = cpu.instret + 1;        // step() counts the SVC after it returns
            r[0] = (uint32_t)count;
            r[1] = (uint32_t)(count >> 32);
            break;
        }

        case 0x40:                                   // DUMP_REGS, to stderr
            fflush(stdout);
            fprintf(stderr, "r0=%08x r1=%08x r2=%08x r3=%08x r4=%08x r5=%08x r6=%08x r7=%08x "
                            "r8=%08x r9=%08x r10=%08x r11=%08x r12=%08x sp=%08x lr=%08x pc=%08x "
                            "NZCV=%d%d%d%d\n",
                    (unsigned)r[0], (unsigned)r[1], (unsigned)r[2], (unsigned)r[3],
                    (unsigned)r[4], (unsigned)r[5], (unsigned)r[6], (unsigned)r[7],
                    (unsigned)r[8], (unsigned)r[9], (unsigned)r[10], (unsigned)r[11],
                    (unsigned)r[12], (unsigned)r[13], (unsigned)r[14], (unsigned)r[15],
                    cpu.n, cpu.z, cpu.c, cpu.v);
            break;

        case 0x42:                                   // TRACE_ON: this SVC is traced
            trace_enable(true);
            break;

        case 0x43:                                   // TRACE_OFF: this SVC is not
            trace_enable(false);
            break;

        default:                                     // no such service
            fault("UNDEFINED");
    }
    return -1;
}
