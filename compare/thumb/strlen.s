@ main(void) is not used: this image enters at _start.
	.syntax unified
	.cpu	cortex-m0
	.thumb

	.section .vectors, "a"
	.word	0x20040000
	.word	_start

	.section .rodata
str:	.asciz	"hello world"

	.text
	.thumb_func
	.global _start
_start:
	ldr r0, =str
	bl strlen
	svc #0x12
	movs r0, #10
	svc #0x10
	movs r0, #0
	svc #0x00

@ in:  r0 = string address (0x124, "hello world")
@ out: r0 = length (11)
	.thumb_func
strlen:
	movs r1, #0
strlen_loop:
	ldrb r2, [r0, r1]
	adds r1, #1
	cmp r2, #0
	bne strlen_loop
	subs r0, r1, #1
	bx lr

	.ltorg
