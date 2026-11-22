@ main(void) is not used: this image enters at _start.
@ adc_sbc: ADC, SBC, NEG, CMN and 64-bit add/subtract
	.syntax unified
	.cpu cortex-m0
	.thumb

	.macro ok cond               @ must branch
	b\cond 1f
	bl fail
1:
	.endm
	.macro flags n, z, c, v      @ check NZCV without changing it
	.if \n
	ok mi
	.else
	ok pl
	.endif
	.if \z
	ok eq
	.else
	ok ne
	.endif
	.if \c
	ok cs
	.else
	ok cc
	.endif
	.if \v
	ok vs
	.else
	ok vc
	.endif
	.endm
	.macro is reg, value         @ uses r7
	ldr r7, =\value
	cmp \reg, r7
	ok eq
	.endm
	.macro setc cin              @ r6 is 0
	.if \cin
	cmp r6, #0
	.else
	cmp r6, #1
	.endif
	.endm
	.macro pool
	b 1f
	.ltorg
1:
	.endm

	.section .vectors, "a"
	.word 0x20040000
	.word _start

	.section .rodata
msg_ok:   .asciz "adc_sbc ok\n"
msg_fail: .asciz "FAIL: check at "

	.text
	.thumb_func
	.global _start
_start:
	movs r6, #0

	@ 0x1_FFFFFFFF + 0x2_00000001 = 0x4_00000000
	ldr r0, =0xFFFFFFFF
	ldr r1, =0x00000001
	ldr r2, =0x00000001
	ldr r3, =0x00000002
	adds r0, r0, r1
	adcs r2, r3
	flags 0, 0, 0, 0
	mov r8, r2                   @ saved for printing
	mov r9, r0
	is r2, 4
	is r0, 0

	@ ADC
	movs r0, #5
	movs r1, #6
	setc 0
	adcs r0, r1
	flags 0, 0, 0, 0
	is r0, 11
	movs r0, #5
	setc 1
	adcs r0, r1
	is r0, 12
	ldr r0, =0x7FFFFFFF
	movs r1, #0
	setc 1
	adcs r0, r1                  @ overflow
	flags 1, 0, 0, 1
	is r0, 0x80000000
	ldr r0, =0xFFFFFFFF
	setc 1
	adcs r0, r1
	flags 0, 1, 1, 0
	is r0, 0
	ldr r0, =0x80000000
	ldr r1, =0x80000000
	setc 0
	adcs r0, r1                  @ carry and overflow
	flags 0, 1, 1, 1
	is r0, 0
	pool

	@ 0x2_00000000 - 1 = 0x1_FFFFFFFF
	movs r0, #0
	movs r1, #1
	movs r2, #2
	movs r3, #0
	subs r0, r0, r1              @ borrow, C = 0
	sbcs r2, r3
	flags 0, 0, 1, 0
	mov r10, r2
	mov r11, r0
	is r2, 1
	is r0, 0xFFFFFFFF

	@ SBC (C = 0 subtracts one more)
	movs r0, #10
	movs r1, #3
	setc 1
	sbcs r0, r1
	flags 0, 0, 1, 0
	is r0, 7
	movs r0, #10
	setc 0
	sbcs r0, r1
	flags 0, 0, 1, 0
	is r0, 6
	ldr r0, =0x80000000
	movs r1, #0
	setc 0
	sbcs r0, r1                  @ overflow
	flags 0, 0, 1, 1
	is r0, 0x7FFFFFFF
	movs r0, #0
	setc 0
	sbcs r0, r1
	flags 1, 0, 0, 0
	is r0, 0xFFFFFFFF
	movs r0, #3
	movs r1, #3
	setc 1
	sbcs r0, r1
	flags 0, 1, 1, 0
	is r0, 0
	pool

	@ NEG and CMN
	movs r1, #0
	negs r0, r1
	flags 0, 1, 1, 0
	is r0, 0
	movs r1, #1
	negs r0, r1
	flags 1, 0, 0, 0
	is r0, 0xFFFFFFFF
	ldr r1, =0x80000000
	negs r0, r1                  @ -(-2^31) overflows
	flags 1, 0, 0, 1
	is r0, 0x80000000
	movs r0, #1
	ldr r1, =0xFFFFFFFF
	cmn r0, r1
	flags 0, 1, 1, 0
	is r0, 1

	@ print both 64-bit results
	mov r0, r8
	svc #0x13
	movs r0, #32
	svc #0x10
	mov r0, r9
	svc #0x13
	movs r0, #10
	svc #0x10
	mov r0, r10
	svc #0x13
	movs r0, #32
	svc #0x10
	mov r0, r11
	svc #0x13
	movs r0, #10
	svc #0x10

	ldr r0, =msg_ok
	svc #0x11
	movs r0, #0
	svc #0x00

	.thumb_func
fail:	mov r4, lr                   @ prints the address of the failed check
	ldr r0, =msg_fail
	svc #0x11
	mov r0, r4
	subs r0, #5                  @ lr = bl + 4, plus the thumb bit
	svc #0x13
	movs r0, #10
	svc #0x10
	movs r0, #1
	svc #0x00
	.ltorg
