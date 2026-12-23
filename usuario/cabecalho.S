; ==========================================================================
; ChaOS / Mailos - Cabeçalho do espaço do usuário (init)
; --------------------------------------------------------------------------
;   deslocamento 8  : assinatura "CUSI" (procurada pelo estágio 2)
;   deslocamento 12 : versão do formato
;   deslocamento 16 : tamanho total em bytes (preenchido após a ligação)
;   deslocamento 20 : reservado
; ==========================================================================
BITS 64
section .cabecalho
global cabecalho_usuario
extern _start

cabecalho_usuario:
    jmp _start
    times 3 db 0
    dd 0x49535543          ; magia "CUSI"
    dd 1                   ; versão do formato
    dd 0                   ; tamanho total em bytes (preenchido na compilação)
    dd 0                   ; reservado
