    .section .text.entry
    .globl _start
_start:
     la    sp, _stack_top
    call kmain
spin:
    j   spin