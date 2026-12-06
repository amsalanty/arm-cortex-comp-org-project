.data
.text
.global main
main:
  li t0, 15
loop_f:
  li t1, 2
  blt t0, t1, done_f
  addi t0, t0, -1
  add a0, a0, t0
  j loop_f
done_f:
  li a7, 1
  ecall
  li a7, 10
  ecall