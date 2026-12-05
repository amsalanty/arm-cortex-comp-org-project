@ main(void) is not used: this image enters at _start.
@ CSCE 2303 assembly template. Keep the vector table; write your program after _start.
	.syntax unified
	.cpu    cortex-m0
	.thumb

	.section .vectors, "a"
	.word 0x20040000        @ initial sp: top of RAM
	.word _start            @ reset vector

	.section .rodata
intro: .asciz "Reading from input file\n"
count: .asciz "Number of bytes read: "
bytes: .asciz "Bytes read: "
newln: .asciz "\n"
	.text
	.thumb_func
	.global _start

_start:
	ldr r0, =intro
	svc #0x11       @ print string
	movs r0, #0      @ r0 = fd = 0 = stdin
	ldr r1, =#0x2003FFFC         @ r1 = buffer start 4 bytes before end of RAM
	movs r2, #100         @ r2 = count = 100 bytes
	svc #0x22

	movs r4, r0

	ldr r0, =count
	svc #0x11    @ print str
	movs r0, r4
	svc #0x12     @ print int
	ldr r0, =newln
	svc #0x11

	movs r0, #0
	movs r2, #4
	svc #0x23   @ write bytes
	ldr r0, =newln
	svc #0x11   @ print str




@ ===================================================================================
	movs    r0, #0
	svc     #0x00             @ EXIT with status 0

	.ltorg                    @ literal pool for the ldr rX, =value constants


