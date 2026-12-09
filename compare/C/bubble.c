#include <stdint.h>

/* Identical input data across Thumb, RV32I, and C */
static int32_t arr[20] = {
    34, 7, 23, 32, 5, 62, 14, 7, 89, 1,
    45, 18, 76, 3, 50, 27, 11, 68, 40, 9
};

/* --- Architecture-specific simulator syscalls --- */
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

/* Vector table required by Cortex-M0 image */
void _start(void);
__attribute__((section(".vectors"), used))
const uint32_t vectors[2] = { 0x20040000u, (uint32_t)_start };

#elif defined(__riscv) || defined(__riscv__)
/* Update syscall numbers / registers below to match your RV32I simulator */
static inline void sys_print_int(int32_t val) {
    register int32_t a0 __asm__("a0") = val;
    register int32_t a7 __asm__("a7") = 1; /* e.g., RARS/Venus print_int */
    __asm__ volatile ("ecall" : "+r"(a0) : "r"(a7) : "memory");
}

static inline void sys_print_char(char c) {
    register int32_t a0 __asm__("a0") = (int32_t)c;
    register int32_t a7 __asm__("a7") = 11; /* e.g., RARS/Venus print_char */
    __asm__ volatile ("ecall" : "+r"(a0) : "r"(a7) : "memory");
}

__attribute__((noreturn))
static inline void sys_exit(int32_t code) {
    register int32_t a0 __asm__("a0") = code;
    register int32_t a7 __asm__("a7") = 10; /* e.g., RARS/Venus exit */
    __asm__ volatile ("ecall" : : "r"(a0), "r"(a7));
    __builtin_unreachable();
}
#else
#error "Unsupported target architecture: pass --target=thumbv6m-none-eabi or --target=riscv32-unknown-elf"
#endif

/* --- Core Algorithm (mirrors your pointer-based assembly) --- */
__attribute__((noinline))
void bubble(int32_t *base, uint32_t count) {
    if (count < 2) return;
    int32_t *end = base + (count - 1);

    while (end > base) {
        for (int32_t *p = base; p < end; ++p) {
            int32_t a = p[0];
            int32_t b = p[1];
            if (a > b) {
                p[0] = b;
                p[1] = a;
            }
        }
        --end;
    }
}

__attribute__((noreturn))
void _start(void) {
    bubble(arr, 20);

    for (uint32_t i = 0; i < 20; ++i) {
        sys_print_int(arr[i]);
        sys_print_char(' ');
    }
    sys_print_char('\n');
    sys_exit(0);
}