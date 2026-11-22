@ main(void) is not used: this image enters at _start.
@ mov_pc: reading and writing pc with MOV and ADD, and a jump table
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

	.section .vectors, "a"
	.word 0x20040000
	.word _start

	.section .rodata
msg_ok:   .asciz "mov_pc ok\n"
msg_fail: .asciz "FAIL: check at "

	.text
	.thumb_func
	.global _start
_start:
	@ pc reads as address + 4
read1:	mov r0, pc
	is r0, read1 + 4
	movs r0, #8
read2:	add r0, pc
	is r0, read2 + 12

	@ mov pc to an even address is fine (no INVSTATE here)
	ldr r1, =jump1
	mov pc, r1
	bl fail
jump1:
	@ bit 0 gets cleared
	ldr r1, =jump2 + 1
	mov pc, r1
	bl fail
jump2:

	@ jump table: case 0 adds 1, case 1 adds 10, case 2 adds 100
	movs r5, #0
	movs r6, #0
loop:	lsls r1, r6, #1
	cmp r6, #2
	bne table_add
	adds r1, #1                  @ odd offset for case 2, bit 0 should be dropped
table_add:
	add pc, r1
	nop
	b case0
	b case1
	b case2
case0:	adds r5, #1
	b next
case1:	adds r5, #10
	b next
case2:	adds r5, #100
next:	adds r6, #1
	cmp r6, #3
	bne loop
	is r5, 111

	@ add pc with a negative offset
	movs r4, #0
	b over
back:	adds r4, #1
	b done_back
over:	ldr r1, =back
	ldr r2, =add_back + 4
	subs r1, r1, r2
add_back:
	add pc, r1
	bl fail
done_back:
	is r4, 1

	ldr r0, =msg_ok
	svc #0x11
	mov r0, r5
	svc #0x12
	movs r0, #10
	svc #0x10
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
