.data
arr: .word 34, 7, 23, 32, 5, 62, 14, 7, 89, 1, 45, 18, 76, 3, 50, 27, 11, 68, 40, 9

.text
.global main
main:
	li a0, 20		  # number of words
	la t2, arr         # t2 = editable location
	addi t3, a0, -1   
	slli t3, t3, 2
	add t3, t3, a1    # exclusive upper limit for position
	mv t4, zero       # did this call contain a switch?
loop_bs:
	bge t2, t3, done_bs
	lw t5, 0(t2)
	lw t6, 4(t2)
	ble t5, t6, continue
	xor t5, t5, t6    # switching consecutive places
	xor t6, t5, t6
	xor t5, t5, t6
	sw t5, 0(t2)      # store switched values
	sw t6, 4(t2)
	li t4, 1
continue:
	addi t2, t2, 4
	j loop_bs
done_bs:
	beqz t4, return
	addi sp, sp, -16
	sw ra, 0(sp)
	call bubble_sort
	lw ra, 0(sp)
	addi sp, sp, 16
	
	li a7, 10
	ecall