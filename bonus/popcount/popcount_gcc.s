@ main(void) is not used: this image enters at _start.
@ same caller as popcount.s, function is GCC 13.2 -O2 output for the given C, copied as is
	.syntax unified
	.cpu	cortex-m0
	.thumb

	.section .vectors, "a"
	.word	0x20040000
	.word	_start

	.section .rodata
	.align 2
inputs:
	.word	0x00000000, 0x00000001, 0x80000000, 0xFFFFFFFF, 0x12345678, 0x0000F0F0
inputs_end:

	.text
	.thumb_func
	.global _start
_start:
	ldr r4, =inputs
	ldr r5, =inputs_end
next:
	ldr r0, [r4]
	bl popcount32
	svc #0x12
	movs r0, #32
	svc #0x10
	adds r4, #4
	cmp r4, r5
	bne next
	movs r0, #10
	svc #0x10
	movs r0, #0
	svc #0x00

	.thumb_func
popcount32:
	movs r3, r0
	movs r0, #0
	cmp r3, #0
	beq .L1
	movs r1, #1
.L3:
	movs r2, r1
	ands r2, r3
	adds r0, r0, r2
	lsrs r3, r3, #1
	bne .L3
.L1:
	bx lr

	.ltorg
