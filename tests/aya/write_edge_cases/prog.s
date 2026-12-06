@ main(void) is not used: this image enters at _start.
@ CSCE 2303 assembly template. Keep the vector table; write your program after _start.
	.syntax unified
	.cpu    cortex-m0
	.thumb

	.section .vectors, "a"
	.word 0x20040000        @ initial sp: top of RAM
	.word _start            @ reset vector

	.section .rodata
zero: .asciz "Will attempt to write zero bytes with garbage pointer\n"
badfd: .asciz "Will attempt to write to a bad file descriptor\n"
rom: .asciz "Will attempt to write from ROM\n"
newln: .asciz "\n"
	.text
	.thumb_func
	.global _start

_start:
	ldr r0, =zero
	svc #0x11       @ print string
	movs r0, #1      @ r0 = fd = 1 = stdout
	ldr r1, =0x20050000         @ r1 = garbage pointer
	movs r2, #0        @ r2 = count = 0 bytes
	svc #0x23      @ write should not fault
	movs r4, r0
	ldr r0, =newln
	svc #0x11       @ print string
	movs r0, r4
	svc #0x12    @ print returned int
	ldr r0, =newln
	svc #0x11       @ print string

	ldr r0, =badfd
	svc #0x11       @ print string
	movs r0, #3      @ r0 = fd = 3 = bad
	ldr r1, =0x20030000         @ r1 = random pointer in RAM
	movs r2, #8        @ r2 = count = 8 bytes
	svc #0x23      @ bad, should return -9
	movs r4, r0
	ldr r0, =newln
	svc #0x11       @ print string
	movs r0, r4
	svc #0x12    @ print returned int
	ldr r0, =newln
	svc #0x11       @ print string

	ldr r0, =rom
	svc #0x11       @ print string
	movs r0, #1      @ r0 = fd = 1 = bad
	ldr r1, =rom         @ r1 = pointer inside rodata (rom)
	movs r2, #8        @ r2 = count = 8 bytes
	svc #0x23      @ should be fine
	movs r4, r0
	ldr r0, =newln
	svc #0x11       @ print string
	movs r0, r4
	svc #0x12    @ print returned int
	ldr r0, =newln
	svc #0x11       @ print string

	



@ ===================================================================================
	movs    r0, #0
	svc     #0x00             @ EXIT with status 0

	.ltorg                    @ literal pool for the ldr rX, =value constants


