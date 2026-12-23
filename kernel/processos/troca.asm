; ============================================================================
; ChaOS / Mailos - Troca de contexto entre processos do núcleo
; ============================================================================

BITS 64
section .text

; void trocar_contexto(u64 *rsp_antigo, u64 rsp_novo)
; Salva os registradores preservados pelo padrão C na pilha atual,
; guarda o ponteiro de pilha e retoma o contexto informado.
global trocar_contexto
trocar_contexto:
    push rbp
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov [rdi], rsp
    mov rsp, rsi
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pop rbp
    ret

; Primeiro código de um processo novo. R12 = função, R13 = dados.
global trampolim_processo
extern finalizar_processo_atual
trampolim_processo:
    mov rdi, r13
    call r12
    call finalizar_processo_atual
.travar:
    hlt
    jmp .travar
