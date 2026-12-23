; ============================================================================
; ChaOS / Mailos - Ponto de entrada do núcleo (64 bits)
; ============================================================================

BITS 64
section .text
global inicio_64
extern kmain
extern bss_inicio
extern bss_fim
extern pilha_topo

inicio_64:
    mov r12, rdi                    ; guarda a informação de boot
    mov rsp, pilha_topo
    xor rbp, rbp

    ; limpa a seção .bss
    mov rdi, bss_inicio
    mov rcx, bss_fim
    sub rcx, rdi
    xor al, al
    rep stosb

    mov rdi, r12
    call kmain

.travar:
    cli
    hlt
    jmp .travar

section .bss
align 16
pilha_espaco:
    resb 65536
pilha_topo:
