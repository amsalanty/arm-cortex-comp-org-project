@ main(void) is not used: this image enters at _start.
@ CSCE 2303 assembly template. Keep the vector table; write your program after _start.
	.syntax unified
	.cpu    cortex-m0
	.thumb

	.section .vectors, "a"
	.word 0x20040000        @ initial sp: top of RAM
	.word _start            @ reset vector

	.section .rodata
prompt: .asciz  "Enter a string:\n"
uppc: .asciz "Uppercase: "
lowc: .asciz "Lowercase: "
dgt: .asciz "Digits: "
newln: .asciz "\n"

	.text
	.thumb_func
	.global _start
_start:
	ldr r0, =prompt
	svc #0x11           @ print
	movs r4, #0         @ r4 = digits
	movs r5, #0         @ r5 = uppercase
	movs r6, #0         @ r6 = lowercase
loop:
	svc #0x14           @ read char into r0

	cmp r0, #0
	beq done
	cmp r0, #10
	beq done
	cmp r0, #13
	beq done            @ done if null character or line break

	cmp r0, #48
	blt loop
	cmp r0, #58
	blt digits
	cmp r0, #65
	blt loop
	cmp r0, #91
	blt uppercase
	cmp r0, #97
	blt loop
	cmp r0, #123
	blt lowercase
	b loop
digits:
	adds r4, #1         @ ++digits
	b loop
uppercase:
	adds r5, #1         @ ++uppercase
	b loop
lowercase:
	adds r6, #1         @ ++lowercase
	b loop
done:
	ldr r0, =uppc
	svc #0x11
	movs r0, r5
	svc #0x12           @ print int
	ldr r0, =newln
	svc #0x11

	ldr r0, =lowc
	svc #0x11
	movs r0, r6
	svc #0x12           @ print int
	ldr r0, =newln
	svc #0x11

	ldr r0, =dgt
	svc #0x11
	movs r0, r4
	svc #0x12           @ print int
	ldr r0, =newln
	svc #0x11


@ ===================================================================================
	movs    r0, #0
	svc     #0x00             @ EXIT with status 0

	.ltorg                    @ literal pool for the ldr rX, =value constants


