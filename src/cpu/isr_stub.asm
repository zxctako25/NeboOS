extern isr_handler

global isr_stub_table
global isr_default

%macro ISR_NOERR 1
global isr%1
isr%1:
    cli
    push dword 0
    push dword %1
    jmp isr_common
%endmacro

%macro ISR_ERR 1
global isr%1
isr%1:
    cli
    push dword %1
    jmp isr_common
%endmacro

%assign i 0
%rep 32
    ISR_NOERR i
%assign i i+1
%endrep

ISR_NOERR 32
ISR_NOERR 33

isr_default:
    cli
    push dword 0
    push dword 255
    jmp isr_common

isr_common:
    pusha
    push ds
    push es
    push fs
    push gs

    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    push esp
    call isr_handler
    add esp, 4

    pop gs
    pop fs
    pop es
    pop ds
    popa
    add esp, 8
    iret

section .rodata
align 4
isr_stub_table:
%assign i 0
%rep 34
    dd isr%+i
%assign i i+1
%endrep
