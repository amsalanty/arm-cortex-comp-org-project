# Beat GCC: popcount32

`popcount.s` is the hand-written version, `popcount_gcc.s` is the same caller with GCC 13.2 `-O2 -mcpu=cortex-m0 -mthumb -ffreestanding -fno-builtin` output for the given C pasted in unchanged. Both were built with the course assembly template and run on refiss v1.1.

Instructions are counted from the trace, from the function's first instruction through `bx lr`, caller excluded.

| x | popcount | hand-written | GCC -O2 |
|---|---|---|---|
| 0x00000000 | 0 | 3 | 5 |
| 0x00000001 | 1 | 8 | 11 |
| 0x80000000 | 1 | 8 | 166 |
| 0xFFFFFFFF | 32 | 132 | 166 |
| 0x12345678 | 13 | 56 | 151 |
| 0x0000F0F0 | 8 | 36 | 86 |
| total | | 243 | 585 |

| | hand-written | GCC -O2 |
|---|---|---|
| code size | 16 bytes (8 instructions) | 22 bytes (11 instructions) |
| instructions, x = 0 | 3 | 5 |
| instructions, x != 0 | 4 + 4 * (number of 1 bits) | 6 + 5 * (index of the highest 1 bit + 1) |

The hand-written loop clears the lowest set bit each time (`x & (x - 1)`), so it runs once per 1 bit instead of once per bit position. Since the number of 1 bits is never more than the highest bit index + 1, it executes fewer instructions than GCC for every input, and it is 6 bytes smaller.

To reproduce: build each `.s` with the course Thumb template (https://godbolt.org/z/e8asPbvj7), run the `.dump` in refiss with the trace on, and count trace lines with pc 0x11e to 0x12d (hand-written) or 0x11e to 0x133 (GCC). Both print `0 1 1 32 13 8`.
