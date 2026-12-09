.data
newln: .asciz "\n"
.align 2
nums: .quad	0x00000000FFFFFFFF, 0x0000000180000000, 0x0000000000000001, 0x00000002FFFFFFFE
	  .quad	0x123456789ABCDEF0, 0x0000000080000000, 0x00000000FFFFFFFF, 0x0FEDCBA987654321
	  .quad	0x0000000000000010, 0x00000003C0000000, 0x00000000FFFFFFF0, 0x1000000000000000
	  .quad	0x00000000DEADBEEF, 0x0000000100000000, 0x0000000012345678, 0x00000000FFFFFFFF
.text
.global main
main:
	la a0, nums     # a0 = nums array base
	li a1, 16     # count = 16
	call sum64

	mv s0, a0     # s0 = low word
	mv a0, a1     # a0 = high word (to print)
	li a7, 34     # print hex
	ecall
	la a0, newln
	li a7, 4     # print string
	ecall
	mv a0, s0     # a0 = low word (to print)
	li a7, 34     # print hex
	ecall
	la a0, newln
	li a7, 4     # print string
	ecall
	
	li a7, 10
	ecall



# in: a0 = array of 64-bit numbers (nums), a1 = count (16)
# out: a0 = low word of the sum, a1 = high word
sum64:
	li t0, 0     # t0 = low-word accumulator
	li t1, 0     # t1 = high-word accumulator
sum_loop:
	lw t2, 0(a0)     # t2 = current low word
	lw t3, 4(a0)     # t3 = current high word
	addi a0, a0, 8     # a0 += 8 move pointer 2 words to next number

	add t0, t0, t2     # compute logic
	sltu t4, t0, t2
	add t1, t1, t3
	add t1, t1, t4

	addi a1, a1, -1     # --count
	bnez a1, sum_loop     # if count not 0

	mv a0, t0
	mv a1, t1
	ret