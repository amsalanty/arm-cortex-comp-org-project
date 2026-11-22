@ main(void) is not used: this image enters at _start.
@ branch_range: B<cond> at +254/-256, B at +2046/-2048, long BL both ways
@ should print abcdefg. the 0xFF padding faults if it ever runs
	.syntax unified
	.cpu cortex-m0
	.thumb

	.section .vectors, "a"
	.word 0x20040000
	.word _start

	.text
	.thumb_func
bl_back:
	movs r0, #'f'
	svc #0x10
	bx lr

	.space 6000, 0xFF

	.thumb_func
	.global _start
_start:
	movs r0, #0
	cmp r0, #0
	beq cond_fwd                 @ +254
	.space 256, 0xFF
cond_fwd:
	movs r0, #'a'
	svc #0x10
	b skip1
cond_back:
	movs r0, #'b'
	svc #0x10
	b after_cond_back
	.space 242, 0xFF
skip1:	movs r1, #1
	cmp r1, #0
	bne cond_back                @ -256
after_cond_back:

	b far_fwd                    @ +2046
	.space 2048, 0xFF
far_fwd:
	movs r0, #'c'
	svc #0x10
	b skip2
far_back:
	movs r0, #'d'
	svc #0x10
	b after_far_back
	.space 2038, 0xFF
skip2:	b far_back                   @ -2048
after_far_back:

	bl bl_fwd
	movs r0, #'g'
	svc #0x10
	movs r0, #10
	svc #0x10
	movs r0, #0
	svc #0x00

	.space 6000, 0xFF
	.thumb_func
bl_fwd:	push {lr}
	movs r0, #'e'
	svc #0x10
	bl bl_back
	pop {pc}
