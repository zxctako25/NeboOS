extern isr_handler

global isr_default
isr_default:
    cli
    pusha
    call isr_handler
    popa
    iret
