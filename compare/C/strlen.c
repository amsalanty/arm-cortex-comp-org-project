#include <stdint.h>

static const char str[] = "hello world";

#if defined(__arm__) || defined(__thumb__)
static inline void sys_print_int(int32_t val) {
    register int32_t r0 __asm__("r0") = val;
    __asm__ volatile ("svc #0x12" : "+r"(r0) : : "memory");
}

static inline void sys_print_char(char c) {
    register int32_t r0 __asm__("r0") = (int32_t)c;
    __asm__ volatile ("svc #0x10" : "+r"(r0) : : "memory");
}

__attribute__((noreturn))
static inline void sys_exit(int32_t code) {
    register int32_t r0 __asm__("r0") = code;
    __asm__ volatile ("svc #0x00" : : "r"(r0));
    __builtin_unreachable();
}

void _start(void);
__attribute__((section(".vectors"), used))
const uint32_t vectors[2] = { 0x20040000u, (uint32_t)_start };

#elif defined(__riscv) || defined(__riscv__)
static inline void sys_print_int(int32_t val) {
    register int32_t a0 __asm__("a0") = val;
    register int32_t a7 __asm__("a7") = 1;
    __asm__ volatile ("ecall" : "+r"(a0) : "r"(a7) : "memory");
}

static inline void sys_print_char(char c) {
    register int32_t a0 __asm__("a0") = (int32_t)c;
    register int32_t a7 __asm__("a7") = 11;
    __asm__ volatile ("ecall" : "+r"(a0) : "r"(a7) : "memory");
}

__attribute__((noreturn))
static inline void sys_exit(int32_t code) {
    register int32_t a0 __asm__("a0") = code;
    register int32_t a7 __asm__("a7") = 10;
    __asm__ volatile ("ecall" : : "r"(a0), "r"(a7));
    __builtin_unreachable();
}

#else
#error "Unsupported target architecture"
#endif

__attribute__((noinline))
uint32_t my_strlen(const char *s) {
    uint32_t len = 0;
    while (s[len] != '\0') {
        ++len;
    }
    return len;
}

__attribute__((noreturn))
void _start(void) {
    /* volatile pointer hides string contents from -O2 constant folding */
    const char * volatile ptr = str;
    uint32_t len = my_strlen(ptr);

    sys_print_int((int32_t)len);
    sys_print_char('\n');
    sys_exit(0);
}