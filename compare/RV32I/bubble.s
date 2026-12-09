.data
arr: .word 34, 7, 23, 32, 5, 62, 14, 7, 89, 1, 45, 18, 76, 3, 50, 27, 11, 68, 40, 9
newln: .asciz "\n"

.text
.global main
_start:
	la a0, arr
	li a1, 20
	call bubble

	la s0, arr
	li s1, 20     # loop index = 20
print:
	lw a0, 0(s0)
	li a7, 1     # print int
	ecall

	la a0, newln
	li a7, 4     # print string
	ecall
	addi s0, s0, 4     # array pointer += 4
	addi s1, s1, -1     # --loop index
	bnez s1, print     # loop if index not zero

	la a0, newln
	li a7, 4     # print string
	ecall
	li   a7, 10     # exit
	ecall



# a0 = array address
# a1 = number of words (20)
bubble:
	addi a1, a1, -1     # a1 = number of words - 1 (19)
	slli a1, a1, 2     # multiply by 4 for byte offset (76)
	add a1, a0, a1     # add array base to get address of a[19]
outer:
	bleu a1, a0, sorted     # if a1 <= a0 (sorted area reached all the way back), sorting is complete
	mv t0, a0     # inner loop pointer = start of array (&arr[0])
inner:
	lw t1, 0(t0)     # t1 = arr[i]
	lw t2, 4(t0)     # t2 = arr[i + 1]
	ble t1, t2, no_swap
	sw t2, 0(t0)     # swap
	sw t1, 4(t0)
no_swap:
	addi t0, t0, 4     # t0 += 4 pointer to next element
	bltu t0, a1, inner
	addi a1, a1, -4     # pull back sorted boundary
	j outer
sorted:
	ret