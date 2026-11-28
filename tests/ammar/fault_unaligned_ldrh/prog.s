@ main(void) is not used: this image enters at _start.
        .syntax unified
        .cpu    cortex-m0
        .thumb

        .section .vectors, "a"
        .word   0x20040000
        .word   _start

        .section .rodata
rom:    .word 0x85FC2024

        .text
        .thumb_func
        .global _start
_start:
	ldr r0, =rom
	adds r0, #1
	ldrh r1, [r0]
	movs r0, #0
	svc #0
.ltorg
