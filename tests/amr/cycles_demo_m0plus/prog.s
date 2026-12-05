@ main(void) is not used: this image enters at _start.
@ cycles_demo_m0plus (run with --cpu m0plus): reads CYCLES (svc 0x31) before and after some work and prints the difference,
@ then the counter the loop built in RAM. Same program in cycles_demo_m0plus with --cpu m0plus.
@
@ cost between the two reads    M0             M0+
@   mov r4, r0                  1              1
@   loop body x10: ldr 2, adds 1, str 2, subs 1
@                               60             60
@   bne taken x9 (1 + refill)   27             18
@   bne not taken x1            1              1
@   bl leaf (1 + 1 + refill)    4              3
@   bx lr (1 + refill)          3              2
@   svc 0x31 (counts itself)    1              1
@   total                       97             86
@ the 11 between them: 9 taken bne + bl + bx, each 1 cheaper on M0+
	.syntax unified
	.cpu cortex-m0
	.thumb
	.section .vectors, "a"
	.word 0x20040000
	.word _start
	.text
	.thumb_func
	.global _start
_start:
	ldr  r6, =0x20000000   @ a RAM word, starts at 0
	movs r5, #10
	svc  #0x31             @ CYCLES: r0 = cycles so far, this svc included
	mov  r4, r0
loop:
	ldr  r1, [r6]          @ one data access
	adds r1, #1
	str  r1, [r6]          @ one data access
	subs r5, #1
	bne  loop
	bl   leaf
	svc  #0x31
	subs r0, r0, r4        @ cycles between the two reads
	svc  #0x12             @ PUTINT
	movs r0, #10
	svc  #0x10             @ newline
	ldr  r0, [r6]          @ the counter: 10 if the loop ran 10 times
	svc  #0x12
	movs r0, #10
	svc  #0x10
	movs r0, #0
	svc  #0x00

	.thumb_func
leaf:
	bx   lr

	.ltorg
