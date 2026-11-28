@ main(void) is not used: this image enters at _start.
        .syntax unified
        .cpu    cortex-m0
        .thumb

        .section .vectors, "a"
        .word   0x20040000
        .word   _start

        .text
        .thumb_func
        .global _start
_start:
	ldr r1, =0x1234F680
	sxtb r0, r1
	bl print
	sxth r0, r1
	bl print
	uxtb r0, r1
	bl print
	uxth r0, r1
	bl print
	rev r0, r1
	bl print
	movs r0, #0
	svc #0

	.thumb_func
print:	svc #0x13
	movs r0, #10
	svc #0x10
	bx lr

.ltorg
