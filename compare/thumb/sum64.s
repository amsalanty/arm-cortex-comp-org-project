@ main(void) is not used: this image enters at _start.
	.syntax unified
	.cpu	cortex-m0
	.thumb

	.section .vectors, "a"
	.word	0x20040000
	.word	_start

	.section .rodata
	.align	2
nums:	.quad	0x00000000FFFFFFFF, 0x0000000180000000, 0x0000000000000001, 0x00000002FFFFFFFE
	.quad	0x123456789ABCDEF0, 0x0000000080000000, 0x00000000FFFFFFFF, 0x0FEDCBA987654321
	.quad	0x0000000000000010, 0x00000003C0000000, 0x00000000FFFFFFF0, 0x1000000000000000
	.quad	0x00000000DEADBEEF, 0x0000000100000000, 0x0000000012345678, 0x00000000FFFFFFFF

	.text
	.thumb_func
	.global _start
_start:
	ldr r0, =nums
	movs r1, #16
	bl sum64
	movs r4, r0
	movs r0, r1
	svc #0x13
	movs r0, #32
	svc #0x10
	movs r0, r4
	svc #0x13
	movs r0, #10
	svc #0x10
	movs r0, #0
	svc #0x00

@ in:  r0 = array of 64-bit numbers (nums), r1 = count (16)
@ out: r0 = low word of the sum, r1 = high word
	.thumb_func
sum64:
	push {r4, r5}
	movs r2, #0
	movs r3, #0
sum_loop:
	ldmia r0!, {r4, r5}
	adds r2, r4
	adcs r3, r5
	subs r1, #1
	bne sum_loop
	movs r0, r2
	movs r1, r3
	pop {r4, r5}
	bx lr

	.ltorg
