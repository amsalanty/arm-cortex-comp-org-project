@ main(void) is not used: this image enters at _start.
@ shifts: LSL/LSR/ASR/ROR by register and by immediate, edge amounts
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
	.macro sreg op, amount, cin  @ r0 = r1 shifted by amount, C = cin before
	mov r0, r1
	ldr r2, =\amount
	.if \cin
	cmp r6, #0                   @ r6 is 0, so C = 1
	.else
	cmp r6, #1                   @ C = 0
	.endif
	\op r0, r2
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
msg_ok:   .asciz "shifts ok\n"
msg_fail: .asciz "FAIL: check at "

	.text
	.thumb_func
	.global _start
_start:
	movs r6, #0
	ldr r1, =0x80000001

	@ LSL
	sreg lsls, 0, 1              @ shift by 0 keeps C
	flags 1, 0, 1, 0
	is r0, 0x80000001
	sreg lsls, 1, 0
	flags 0, 0, 1, 0
	is r0, 0x00000002
	sreg lsls, 31, 1
	flags 1, 0, 0, 0
	is r0, 0x80000000
	sreg lsls, 32, 0             @ C = bit 0
	flags 0, 1, 1, 0
	is r0, 0
	sreg lsls, 33, 1
	flags 0, 1, 0, 0
	is r0, 0
	sreg lsls, 255, 1
	flags 0, 1, 0, 0
	is r0, 0
	sreg lsls, 256, 1            @ only the bottom byte counts, so this is 0
	flags 1, 0, 1, 0
	is r0, 0x80000001
	pool

	@ LSR
	sreg lsrs, 0, 0
	flags 1, 0, 0, 0
	is r0, 0x80000001
	sreg lsrs, 1, 0
	flags 0, 0, 1, 0
	is r0, 0x40000000
	sreg lsrs, 31, 1
	flags 0, 0, 0, 0
	is r0, 1
	sreg lsrs, 32, 0             @ C = bit 31
	flags 0, 1, 1, 0
	is r0, 0
	sreg lsrs, 33, 1
	flags 0, 1, 0, 0
	is r0, 0
	pool

	@ ASR
	sreg asrs, 0, 1
	flags 1, 0, 1, 0
	is r0, 0x80000001
	sreg asrs, 1, 0
	flags 1, 0, 1, 0
	is r0, 0xC0000000
	sreg asrs, 31, 1
	flags 1, 0, 0, 0
	is r0, 0xFFFFFFFF
	sreg asrs, 32, 0
	flags 1, 0, 1, 0
	is r0, 0xFFFFFFFF
	sreg asrs, 33, 0
	flags 1, 0, 1, 0
	is r0, 0xFFFFFFFF
	ldr r1, =0x40000000          @ positive number this time
	sreg asrs, 33, 1
	flags 0, 1, 0, 0
	is r0, 0
	ldr r1, =0x80000001
	pool

	@ ROR
	sreg rors, 0, 0
	flags 1, 0, 0, 0
	is r0, 0x80000001
	sreg rors, 1, 0
	flags 1, 0, 1, 0
	is r0, 0xC0000000
	sreg rors, 4, 1
	flags 0, 0, 0, 0
	is r0, 0x18000000
	sreg rors, 32, 0             @ value unchanged but C still updated
	flags 1, 0, 1, 0
	is r0, 0x80000001
	sreg rors, 33, 0
	flags 1, 0, 1, 0
	is r0, 0xC0000000
	pool

	@ immediate shifts
	cmp r6, #0
	lsls r0, r1, #0              @ really movs, C unchanged
	flags 1, 0, 1, 0
	is r0, 0x80000001
	cmp r6, #1
	lsls r0, r1, #0
	flags 1, 0, 0, 0
	is r0, 0x80000001
	cmp r6, #1
	lsrs r0, r1, #32
	flags 0, 1, 1, 0
	is r0, 0
	cmp r6, #1
	asrs r0, r1, #32
	flags 1, 0, 1, 0
	is r0, 0xFFFFFFFF
	cmp r6, #0
	lsls r0, r1, #31
	flags 1, 0, 0, 0
	is r0, 0x80000000
	cmp r6, #1
	lsrs r0, r1, #1
	flags 0, 0, 1, 0
	is r0, 0x40000000
	cmp r6, #0
	asrs r0, r1, #31
	flags 1, 0, 0, 0
	is r0, 0xFFFFFFFF
	pool

	@ shifts don't touch V
	ldr r0, =0x7FFFFFFF
	adds r0, #1                  @ V = 1
	movs r2, #1
	lsls r0, r2
	flags 0, 1, 1, 1
	is r0, 0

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
