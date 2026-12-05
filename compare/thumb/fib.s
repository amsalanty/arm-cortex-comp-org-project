@ main(void) is not used: this image enters at _start.
	.syntax unified
	.cpu	cortex-m0
	.thumb

	.section .vectors, "a"
	.word	0x20040000
	.word	_start

	.text
	.thumb_func
	.global _start
_start:
	movs r0, #15
	bl fib
	svc #0x12
	movs r0, #10
	svc #0x10
	movs r0, #0
	svc #0x00

@ in:  r0 = n (15)
@ out: r0 = fib(n) (610)
	.thumb_func
fib:
	cmp r0, #2
	blt fib_base
	push {r4, r5, lr}
	movs r4, r0
	subs r0, #1
	bl fib
	movs r5, r0
	subs r0, r4, #2
	bl fib
	adds r0, r5
	pop {r4, r5, pc}
fib_base:
	bx lr

	.ltorg
