@ main(void) is not used: this image enters at _start.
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
	movs r1, r0
	beq done
	movs r0, #0
loop:
	adds r0, #1
	subs r2, r1, #1
	ands r1, r2
	bne loop
done:
	bx lr

	.ltorg
