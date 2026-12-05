@ main(void) is not used: this image enters at _start.
	.syntax unified
	.cpu	cortex-m0
	.thumb

	.section .vectors, "a"
	.word	0x20040000
	.word	_start

	.data
arr:	.word	34, 7, 23, 32, 5, 62, 14, 7, 89, 1, 45, 18, 76, 3, 50, 27, 11, 68, 40, 9

	.text
	.thumb_func
	.global _start
_start:
	ldr r0, =arr
	movs r1, #20
	bl bubble
	ldr r4, =arr
	movs r5, #20
print:
	ldr r0, [r4]
	svc #0x12
	movs r0, #32
	svc #0x10
	adds r4, #4
	subs r5, #1
	bne print
	movs r0, #10
	svc #0x10
	movs r0, #0
	svc #0x00

@ in:  r0 = array address (0x20000000), r1 = number of words (20)
@ out: array sorted in place, signed, ascending
	.thumb_func
bubble:
	push {r4}
	subs r1, #1
	lsls r1, r1, #2
	adds r1, r0, r1
outer:
	cmp r1, r0
	bls sorted
	movs r2, r0
inner:
	ldr r3, [r2]
	ldr r4, [r2, #4]
	cmp r3, r4
	ble no_swap
	str r4, [r2]
	str r3, [r2, #4]
no_swap:
	adds r2, #4
	cmp r2, r1
	blo inner
	subs r1, #4
	b outer
sorted:
	pop {r4}
	bx lr

	.ltorg
