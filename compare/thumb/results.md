# Thumb results (hand-written)

Measured from the first instruction of the function through its return, from refiss traces. Caller, I/O and exit are excluded. Cycles use the course model (section 8).

| program | input | output | code size (bytes) | instructions | cycles m0 | cycles m0+ | CPI m0 | CPI m0+ |
|---|---|---|---|---|---|---|---|---|
| strlen | "hello world" | 11 | 14 | 51 | 87 | 75 | 1.706 | 1.471 |
| bubble sort | 34 7 23 32 5 62 14 7 89 1 45 18 76 3 50 27 11 68 40 9 | sorted ascending | 40 | 1611 | 2757 | 2464 | 1.711 | 1.529 |
| fib | n = 15 | 610 | 28 | 13807 | 31559 | 26627 | 2.286 | 1.928 |
| sum64 | 16 values in sum64.s | 0x32222230D3043774 | 24 | 87 | 155 | 139 | 1.782 | 1.598 |

sum64 input (64-bit, hex):
00000000FFFFFFFF, 0000000180000000, 0000000000000001, 00000002FFFFFFFE,
123456789ABCDEF0, 0000000080000000, 00000000FFFFFFFF, 0FEDCBA987654321,
0000000000000010, 00000003C0000000, 00000000FFFFFFF0, 1000000000000000,
00000000DEADBEEF, 0000000100000000, 0000000012345678, 00000000FFFFFFFF
