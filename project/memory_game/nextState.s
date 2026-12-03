        .text
        .p2align 1,0
        .global next_state
next_state:
        and     #0xff, r12
        and     #0xff, r13
        mov     r12, r14
        rla     r14
        rla     r14
        rla     r14
        sub     r12, r14
        add     r13, r14
        mov.b   table(r14), r12
        ret
        .section .rodata
table:
        .byte      1,    0,     0,    0,   0,   0,   0
        .byte      1,    2,     1,    1,   1,   1,   1
        .byte      2,    2,     1,    1,   3,   4,   2
        .byte      3,    3,     3,    3,   3,   3,   0
        .byte      4,    4,     4,    4,   4,   4,   0
