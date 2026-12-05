@ main(void) is not used: this image enters at _start.
@ CSCE 2303 assembly template. Keep the vector table; write your program after _start.
	.syntax unified
	.cpu    cortex-m0
	.thumb

	.section .vectors, "a"
	.word 0x20040000        @ initial sp: top of RAM
	.word _start            @ reset vector

	.section .rodata
intro: .asciz "Will attempt to write too many bytes from beyond RAM limit\n"
	.text
	.thumb_func
	.global _start

_start:
	ldr r0, =intro
	svc #0x11       @ print string
	movs r0, #1      @ r0 = fd = 1 = stdout
	ldr r1, =#0x2003FFFC         @ r1 = buffer start 4 bytes before end of RAM
	movs r2, #8         @ r2 = count = 8 bytes
	svc #0x23



@ ===================================================================================
	movs    r0, #0
	svc     #0x00             @ EXIT with status 0

	.ltorg                    @ literal pool for the ldr rX, =value constants


