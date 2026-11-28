@ main(void) is not used: this image enters at _start.
        .syntax unified
        .cpu    cortex-m0
        .thumb

        .section .vectors, "a"
        .word   0x20040000
        .word   _start

        .section .rodata
vals:   .word 0x80, 0x8001

        .text
        .thumb_func
        .global _start
_start:
	ldr r2, =vals
	movs r3, #0
	movs r4, #4
	ldrb r0, [r2]
	ldrb r1, [r2, r4]
	bl print
	ldrsb r0, [r2, r3]
	ldrsb r1, [r2, r4]
	bl print
	ldrh r0, [r2]
	ldrh r1, [r2, r4]
	bl print
	ldrsh r0, [r2, r3]
	ldrsh r1, [r2, r4]
	bl print
	movs r0, #0
	svc #0
	
	.thumb_func
print:	svc #0x13
	movs r0, #10
	svc #0x10
	movs r0, r1
	svc #0x13
	movs r0, #10
	svc #0x10
	svc #0x10
	bx lr

	.ltorg