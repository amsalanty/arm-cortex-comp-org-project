#include <stdint.h>

static const uint64_t nums[16] = {
    0x00000000FFFFFFFFULL, 0x0000000180000000ULL, 0x0000000000000001ULL, 0x00000002FFFFFFFEULL,
    0x123456789ABCDEF0ULL, 0x0000000080000000ULL, 0x00000000FFFFFFFFULL, 0x0FEDCBA987654321ULL,
    0x0000000000000010ULL, 0x00000003C0000000ULL, 0x00000000FFFFFFF0ULL, 0x1000000000000000ULL,
    0x00000000DEADBEEFULL, 0x0000000100000000ULL, 0x0000000012345678ULL, 0x00000000FFFFFFFFULL
};

#if defined(__arm__) || defined(__thumb__)
static inline void sys_print_hex(uint32_t val) {
    register uint32_t r0 __asm__("r0") = val;
    __asm__ volatile ("svc #0x13" : "+r"(r0) : : "memory");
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
static inline void sys_print_hex(uint32_t val) {
    register uint32_t a0 __asm__("a0") = val;
    register uint32_t a7 __asm__("a7") = 34; /* update to match your RV32I hex ecall */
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
uint64_t sum64(const uint64_t *arr, uint32_t count) {
    uint64_t total = 0;
    for (uint32_t i = 0; i < count; ++i) {
        total += arr[i];
    }
    return total;
}

__attribute__((noreturn))
void _start(void) {
    /* volatile pointer prevents -O2 from precomputing the sum of const nums */
    const uint64_t * volatile ptr = nums;
    uint64_t total = sum64(ptr, 16);

    uint32_t low  = (uint32_t)(total & 0xFFFFFFFFULL);
    uint32_t high = (uint32_t)(total >> 32);

    sys_print_hex(high);
    sys_print_char(' ');
    sys_print_hex(low);
    sys_print_char('\n');
    sys_exit(0);
}