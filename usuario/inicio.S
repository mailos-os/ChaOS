; ==========================================================================
; ChaOS / Mailos - Ponto de entrada do espaço do usuário (init)
; ==========================================================================
BITS 64
section .text
global _start
extern usuario_main

_start:
    and rsp, -16
    call usuario_main
.hang:
    mov rax, 0          ; SYS_SAIR
    int 0x80
    jmp .hang
