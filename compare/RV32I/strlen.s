.data
str: .asciz "hello world"
newln: .asciz "\n"

.text
.global main
main:
	la a0, str     # Load base memory address of 'str' into a0 (1st argument register)
	call strlen     # Jump and Link: call 'strlen' and save return address in ra (x1)

	li a7, 1     # print int
	ecall
	la a0, newln
	li a7, 4     # print string
	ecall
	
	li a7, 10
	ecall



# in:  a0 = string address ("hello world")
# out: a0 = length (11)
strlen:
	li t0, 0     # counter = 0
strlen_loop:
	add  t1, a0, t0     # Current char address = base a0 + offset t0
	lbu  t2, 0(t1)
	addi t0, t0, 1     # ++counter
	bnez t2, strlen_loop      # continue loop until null terminator is read
	addi a0, t0, -1     # Subtract 1 from t0 to exclude the null terminator and store length in a0
	ret