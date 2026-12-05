section .multiboot
align 4
    dd 0x1BADB002
    dd 0x04
    dd -(0x1BADB002 + 0x04)
    dd 0
    dd 0
    dd 0
    dd 0
    dd 0
    dd 0
    dd 0
    dd 0

section .text
global _start
extern kernel_main

_start:
    cli
    mov esp, stack_top
    push ebx
    call kernel_main

.hang:
    hlt
    jmp .hang

section .bss
align 16
stack_bottom:
    resb 16384
stack_top:
