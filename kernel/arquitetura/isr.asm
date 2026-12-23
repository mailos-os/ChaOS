; ============================================================================
; ChaOS / Mailos - Stubs de interrupção e exceções (64 bits)
; ----------------------------------------------------------------------------
; Cada vetor empilha o número da interrupção (e um código de erro falso quando
; a CPU não empilha um) e salta para o tratador comum, que salva os registradores,
; chama o código em C e retorna com IRETQ.
; ============================================================================

BITS 64
section .text

extern tratar_interrupcao

%macro ISR_SEM_ERRO 1
global isr%1
isr%1:
    push qword 0
    push qword %1
    jmp estouro_comum
%endmacro

%macro ISR_COM_ERRO 1
global isr%1
isr%1:
    push qword %1
    jmp estouro_comum
%endmacro

; --- Exceções 0..31 (as que têm código de erro: 8,10,11,12,13,14,17,21,29,30) ---
%assign i 0
%rep 32
    %if i = 8 || i = 10 || i = 11 || i = 12 || i = 13 || i = 14 || i = 17 || i = 21 || i = 29 || i = 30
        ISR_COM_ERRO i
    %else
        ISR_SEM_ERRO i
    %endif
    %assign i i+1
%endrep

; --- IRQs 32..47 ---
%assign i 32
%rep 16
    ISR_SEM_ERRO i
    %assign i i+1
%endrep

; --- Chamada de sistema 0x80 ---
ISR_SEM_ERRO 128

estouro_comum:
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push rbp
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15

    mov rdi, rsp                    ; registradores_t *
    mov rbp, rsp
    and rsp, -16
    cld
    call tratar_interrupcao
    mov rsp, rbp

    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rbp
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax
    add rsp, 16                     ; número + código de erro
    iretq
