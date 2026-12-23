/* ==========================================================================
 * ChaOS / Mailos - Tabela de Descritores de Interrupção (IDT)
 * ========================================================================== */
#ifndef CHAOS_IDT_H
#define CHAOS_IDT_H

#include "../tipos.h"

/* Contexto salvo pelo stub de interrupção (ordem idêntica à pilha do isr.asm). */
typedef struct {
    u64 r15, r14, r13, r12, r11, r10, r9, r8;
    u64 rbp, rdi, rsi, rdx, rcx, rbx, rax;
    u64 numero, erro, rip, cs, rflags, rsp, ss;
} registradores_t;

typedef void (*tratador_irq_t)(registradores_t *);

void idt_iniciar(void);
void idt_definir_vetor(int numero, void (*funcao)(void), u8 nivel);
void irq_registrar(int irq, tratador_irq_t funcao);

#endif
