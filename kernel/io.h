/* ==========================================================================
 * ChaOS / Mailos - Portas de entrada/saída e instruções privilegiadas
 * ========================================================================== */
#ifndef CHAOS_IO_H
#define CHAOS_IO_H

#include "tipos.h"

/* --- Portas de E/S x86 --- */
static inline void saida_porta8(u16 porta, u8 valor)
{
    __asm__ volatile("outb %0, %1" : : "a"(valor), "Nd"(porta));
}

static inline u8 entrada_porta8(u16 porta)
{
    u8 valor;
    __asm__ volatile("inb %1, %0" : "=a"(valor) : "Nd"(porta));
    return valor;
}

static inline void saida_porta16(u16 porta, u16 valor)
{
    __asm__ volatile("outw %0, %1" : : "a"(valor), "Nd"(porta));
}

static inline u16 entrada_porta16(u16 porta)
{
    u16 valor;
    __asm__ volatile("inw %1, %0" : "=a"(valor) : "Nd"(porta));
    return valor;
}

static inline void saida_porta32(u16 porta, u32 valor)
{
    __asm__ volatile("outl %0, %1" : : "a"(valor), "Nd"(porta));
}

static inline u32 entrada_porta32(u16 porta)
{
    u32 valor;
    __asm__ volatile("inl %1, %0" : "=a"(valor) : "Nd"(porta));
    return valor;
}

/* --- Controle de interrupções --- */
static inline void desabilitar_interrupcoes(void)
{
    __asm__ volatile("cli" ::: "memory");
}

static inline void habilitar_interrupcoes(void)
{
    __asm__ volatile("sti" ::: "memory");
}

static inline void aguardar_interrupcao(void)
{
    __asm__ volatile("hlt");
}

static inline u64 ler_cr2(void)
{
    u64 valor;
    __asm__ volatile("mov %%cr2, %0" : "=r"(valor));
    return valor;
}

static inline u64 ler_cr3(void)
{
    u64 valor;
    __asm__ volatile("mov %%cr3, %0" : "=r"(valor));
    return valor;
}

static inline void escrever_cr3(u64 valor)
{
    __asm__ volatile("mov %0, %%cr3" : : "r"(valor) : "memory");
}

#endif
