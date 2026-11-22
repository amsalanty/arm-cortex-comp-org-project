@ main(void) is not used: this image enters at _start.
@ bl_bx: calls and returns with BL, BX and BLX
	.syntax unified
	.cpu cortex-m0
	.thumb

	.macro ok cond               @ must branch
	b\cond 1f
	bl fail
1:
	.endm
	.macro is reg, value         @ uses r7
	ldr r7, =\value
	cmp \reg, r7
	ok eq
	.endm
	.macro newline
	movs r0, #10
	svc #0x10
	.endm

	.section .vectors, "a"
	.word 0x20040000
	.word _start

	.section .rodata
msg_ok:   .asciz "bl_bx ok\n"
msg_fail: .asciz "FAIL: check at "

	.text
	.thumb_func
twice:	adds r0, r0, r0              @ defined before _start so the bl goes backward
	bx lr

	.thumb_func
	.global _start
_start:
	@ lr after bl = next instruction | 1
call1:	bl get_lr
	is r0, call1 + 5

	movs r0, #21
	bl twice
	is r0, 42
	svc #0x12
	newline

	@ nested call: 3*3 + 1
	movs r0, #3
	bl outer
	is r0, 10
	svc #0x12
	newline

	@ recursion: 10 + 9 + ... + 1
	movs r0, #10
	bl sum
	is r0, 55
	svc #0x12
	newline

	@ blx through a table: (7+1) + (7*2) + (7-3) = 26
	movs r5, #0
	movs r6, #0
	ldr r4, =table
ptr:	ldr r3, [r4, r6]
	movs r0, #7
blx1:	blx r3
	adds r5, r5, r0
	adds r6, #4
	cmp r6, #12
	bne ptr
	is r5, 26
	mov r0, r5
	svc #0x12
	newline
	ldr r3, =get_lr
blx2:	blx r3
	is r0, blx2 + 3              @ blx is 2 bytes

	@ blx lr has to use the old lr
	ldr r0, =blx_target + 1
	mov lr, r0
blx3:	blx lr
	bl fail
blx_target:
	mov r0, lr
	is r0, blx3 + 3

	@ bx to an adr address + 1
	adr r0, landing
	adds r0, #1
	bx r0
	bl fail
	.align 2
landing:
	movs r0, #0

	ldr r0, =msg_ok
	svc #0x11
	movs r0, #0
	svc #0x00

	.thumb_func
get_lr:	mov r0, lr
	bx lr

	.thumb_func
inner:	muls r0, r0, r0
	bx lr

	.thumb_func
outer:	push {lr}
	bl inner
	adds r0, #1
	pop {pc}

	.thumb_func
sum:	push {r4, lr}
	cmp r0, #0
	beq 1f
	movs r4, r0
	subs r0, #1
	bl sum
	adds r0, r0, r4
1:	pop {r4, pc}

	.thumb_func
plus1:	adds r0, #1
	bx lr
	.thumb_func
times2:	lsls r0, r0, #1
	bx lr
	.thumb_func
minus3:	subs r0, #3
	bx lr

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

	.align 2
table:	.word plus1, times2, minus3
