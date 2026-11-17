        .syntax unified
        .cpu    cortex-m0
        .thumb

        .equ    SVC_EXIT,   0x00
        .equ    SVC_PUTS,   0x11
        .equ    SVC_PUTINT, 0x12
        .equ    SVC_GETINT, 0x15

        .equ    UNSIGNED_OUTPUT, 1

        .equ    STACK_TOP, 0x20001000

        .section .vectors, "a"
        .word   STACK_TOP
        .word   _start

        .text
        .global _start

        .thumb_func
_start:
        ldr     r0, =msg_dividend
        svc     #SVC_PUTS
        svc     #SVC_GETINT
        movs    r4, r0

        ldr     r0, =msg_divisor
        svc     #SVC_PUTS
        svc     #SVC_GETINT
        movs    r5, r0

        cmp     r5, #0
        beq     div_by_zero

        movs    r0, r4
        movs    r1, r5
        bl      udiv32
        movs    r4, r0
        movs    r5, r1

        ldr     r0, =msg_quotient
        svc     #SVC_PUTS
        movs    r0, r4
        bl      print_num

        ldr     r0, =msg_remainder
        svc     #SVC_PUTS
        movs    r0, r5
        bl      print_num

        ldr     r0, =msg_newline
        svc     #SVC_PUTS
        b       done

div_by_zero:
        ldr     r0, =msg_div_zero
        svc     #SVC_PUTS

done:
        movs    r0, #0
        svc     #SVC_EXIT

        .thumb_func
udiv32:
        push    {r4, lr}
        movs    r2, #0
        movs    r3, #0
        movs    r4, #32

div_loop:
        lsls    r2, r2, #1
        lsls    r0, r0, #1
        adcs    r3, r3
        bcs     div_subtract
        cmp     r3, r1
        bcc     div_next

div_subtract:
        subs    r3, r3, r1
        adds    r2, r2, #1

div_next:
        subs    r4, r4, #1
        bne     div_loop

        movs    r0, r2
        movs    r1, r3
        pop     {r4, pc}

        .thumb_func
print_num:
.if UNSIGNED_OUTPUT
        push    {r4, lr}
        sub     sp, #16
        add     r4, sp, #12
        movs    r1, #0
        strb    r1, [r4]

pn_loop:
        movs    r1, #10
        bl      udiv32
        adds    r1, r1, #'0'
        subs    r4, r4, #1
        strb    r1, [r4]
        cmp     r0, #0
        bne     pn_loop

        movs    r0, r4
        svc     #SVC_PUTS
        add     sp, #16
        pop     {r4, pc}
.else
        svc     #SVC_PUTINT
        bx      lr
.endif

        .ltorg

msg_dividend:   .asciz  "Enter the dividend: "
msg_divisor:    .asciz  "Enter the divisor: "
msg_quotient:   .asciz  "Quotient = "
msg_remainder:  .asciz  "\nRemainder = "
msg_newline:    .asciz  "\n"
msg_div_zero:   .asciz  "Error: division by zero\n"
