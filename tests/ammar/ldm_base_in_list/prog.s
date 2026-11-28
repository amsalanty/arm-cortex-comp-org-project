@ main(void) is not used: this image enters at _start.
        .syntax unified
        .cpu    cortex-m0
        .thumb

        .section .vectors, "a"
        .word   0x20040000
        .word   _start

        .section .rodata
vals:   .word   0x11111111, 0x22222222

        .text
        .thumb_func
        .global _start
_start:
	
        ldr r0, =vals
        ldmia r0, {r0, r1}
	svc #0x13
	movs r0, #10
	svc #0x10
	movs r0, r1
	svc #0x13
	movs r0, #10
	svc #0x10
	movs r0, #0
	svc #0x00

        .ltorg