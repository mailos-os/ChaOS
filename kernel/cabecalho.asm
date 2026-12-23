; ============================================================================
; ChaOS / Mailos - Cabeçalho do núcleo
; ----------------------------------------------------------------------------
; Fica no início do binário (1 MiB) e começa com um salto para o código de
; entrada. Os metadados ficam depois do salto:
;   deslocamento 8  : assinatura "COSK" (procurada pelo estágio 2)
;   deslocamento 12 : versão do formato
;   deslocamento 16 : tamanho total em bytes (preenchido após a ligação)
;   deslocamento 20 : reservado
; ============================================================================

BITS 64
section .cabecalho
global cabecalho_nucleo
extern inicio_64

cabecalho_nucleo:
    jmp inicio_64
    times 3 db 0            ; preenche até o deslocamento 8
    dd 0x4B534F43          ; magia "COSK"
    dd 1                   ; versão do formato
    dd 0                   ; tamanho total em bytes (preenchido na compilação)
    dd 0                   ; reservado
