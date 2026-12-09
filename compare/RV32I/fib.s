.data
newln: .asciz "\n"
.text
.global main
main:
	li sp, 0x20040000
    li a0, 15
    call fib

	li a7, 1     # print int
	ecall
	la a0, newln
	li a7, 4     # print string
	ecall

	li   a7, 10
	ecall



# in:  a0 = n (15)
# out: a0 = fib(n) (610)
fib:
	li t0, 2
	blt  a0, t0, fib_base

	addi sp, sp, -16     # store stuff on stack
	sw ra, 8(sp)
	sw s0, 4(sp)
	sw s1, 0(sp)

	mv s0, a0     # Preserve current n in s0
	addi a0, a0, -1
	call fib     # Recursive: a0 = fib(n - 1)
	mv s1, a0     # preserve result in s1

	addi a0, s0, -2
	call fib     # Recursive call: a0 = fib(n - 2)
	add a0, a0, s1     # a0 = fib(n - 2) + fib(n - 1)

	lw s1, 0(sp)     # restore stuff from stack
	lw s0, 4(sp)
	lw ra, 8(sp)
	addi sp, sp, 16
fib_base:
	ret