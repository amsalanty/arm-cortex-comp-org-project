@ main(void) is not used: this image enters at _start.
@ conditions: every condition code, taken and not taken
	.syntax unified
	.cpu cortex-m0
	.thumb

	.macro ok cond               @ must branch
	b\cond 1f
	bl fail
1:
	.endm
	.macro no cond               @ must not branch
	b\cond 2f
	b 1f
2:	bl fail
1:
	.endm

	.section .vectors, "a"
	.word 0x20040000
	.word _start

	.section .rodata
msg_ok:   .asciz "conditions ok\n"
msg_fail: .asciz "FAIL: check at "

	.text
	.thumb_func
	.global _start
_start:
	@ 5 == 5: N0 Z1 C1 V0
	movs r0, #5
	cmp r0, #5
	ok eq
	no ne
	ok cs
	no cc
	no mi
	ok pl
	no vs
	ok vc
	no hi
	ok ls
	ok ge
	no lt
	no gt
	ok le

	@ 3 - 5 = -2: N1 Z0 C0 V0
	movs r0, #3
	cmp r0, #5
	no eq
	ok ne
	no cs
	ok cc
	ok mi
	no pl
	no vs
	ok vc
	no hi
	ok ls
	no ge
	ok lt
	no gt
	ok le

	@ 5 - 3: N0 Z0 C1 V0
	movs r0, #5
	cmp r0, #3
	no eq
	ok ne
	ok cs
	no cc
	no mi
	ok pl
	no vs
	ok vc
	ok hi
	no ls
	ok ge
	no lt
	ok gt
	no le

	@ 0x80000000 - 1: N0 Z0 C1 V1 (bigger unsigned, smaller signed)
	ldr r0, =0x80000000
	cmp r0, #1
	no eq
	ok ne
	ok cs
	no cc
	no mi
	ok pl
	ok vs
	no vc
	ok hi
	no ls
	no ge
	ok lt
	no gt
	ok le

	@ 1 - (-1): N0 Z0 C0 V0 (smaller unsigned, bigger signed)
	movs r0, #1
	movs r1, #0
	mvns r1, r1                  @ r1 = 0xFFFFFFFF
	cmp r0, r1
	no eq
	ok ne
	no cs
	ok cc
	no mi
	ok pl
	no vs
	ok vc
	no hi
	ok ls
	ok ge
	no lt
	ok gt
	no le

	@ 0x7FFFFFFF + 1 overflows: N1 Z0 C0 V1
	ldr r0, =0x7FFFFFFF
	adds r0, #1
	no eq
	ok ne
	no cs
	ok cc
	ok mi
	no pl
	ok vs
	no vc
	no hi
	ok ls
	ok ge
	no lt
	ok gt
	no le

	@ backward loops
	movs r0, #10
	movs r1, #0
3:	adds r1, #2
	subs r0, #1
	bne 3b
	cmp r1, #20
	ok eq
	movs r0, #0
4:	adds r0, #3
	cmp r0, #9
	blt 4b
	cmp r0, #9
	ok eq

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
