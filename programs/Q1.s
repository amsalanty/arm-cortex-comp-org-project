@ main(void) is not used: entry is _start.
        .syntax unified
        .cpu    cortex-m0
        .thumb

        .section .vectors, "a"
        .word   0x20040000
        .word   _start
.section .rodata
p_first: .asciz "Enter the first value: "
p_last:	 .asciz "Enter the last value: "
p_step:	 .asciz "Enter the step: "
m_count: .asciz "\nCount = "
m_sum:	 .asciz "\nSum = "
m_err:	 .asciz "Error: step must be positive."

	.text
	.global _start
	.thumb_func
_start:	
	ldr r0, =p_first
	bl read_int
	movs r4, r0	@ r4 = first
	ldr r0, =p_last
	bl read_int
	movs r5, r0	@ r5 = last
	ldr r0, =p_step
	bl read_int
	movs r6, r0	@ r6 = step
	cmp r6, 0
	ble bad_step
	movs r0, r4	@r0 = r4 = first
	movs r1, r5	@r1 = r5 = last
	movs r2, r6	@r2 = r6 = step
	bl count_sum
	movs r4, r0	@r4 = r0 = count
	movs r5, r1	@r5 = r1 = sum
	ldr r0, =m_count
	movs r1, r4
	bl print_labeled
	ldr r0, =m_sum
	movs r1, r5
	bl print_labeled
	b exit
bad_step:
	ldr r0, =m_err
	svc #0x11
exit:
	movs r0, 0
	svc #0x00


@arg:
@ r0 prompt

@ret:
@ r0 num

.thumb_func
read_int:
	svc #0x11
	svc #0x15
	bx lr


@ arg:
@ r0 first
@ r1 last
@ r2 step

@ ret:
@ r0 count
@ r1 sum

.thumb_func
count_sum:
	push {r4, r5}
	movs r4, r0	@iterator
	movs r5, r1	@max value
	movs r1, #0
	movs r0, #0
cs_loop: 
	cmp r4, r5
	bgt cs_complete
	adds r1, r4
	adds r4, r2
	adds r0, #1
	b cs_loop
cs_complete:
	pop {r4, r5}
	bx lr


@ arg:
@ r0 label
@ r1 number

@ ret:
@ none

.thumb_func
print_labeled:
	svc #0x11
	movs r0, r1
	svc #0x12
	bx lr
