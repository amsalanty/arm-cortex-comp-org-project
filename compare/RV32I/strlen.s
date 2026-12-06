.data
prompt: .asciz "\nPlease enter your sentence.\n"
len: .asciz "\Length: "
end: " characters\n"
char: .space 1

.text
.global main
main:
	li a7, 4            # Service 4 = print string
	la a0, prompt
	ecall

	li s9, 0			# initialize counter to 0
	
loop:
	li a7, 12           # Service 12: Read char
	la a0, char
	ecall
	
	beq a0, x0, done    # exit if null terminator
	beq a0, s2, done    # exit if enter clicked
	addi s9, s9, 1
	j loop
	
done:
	# print stuff
	li a7, 4
	la a0, len
	ecall
	li a7, 1
	mv a0, s9
	ecall
	li a7, 4
	la a0, end
	ecall
	
	li a7, 10
	ecall