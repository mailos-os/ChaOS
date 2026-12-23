/* ==========================================================================
 * ChaOS / Mailos - GDT própria para modo longo de 64 bits
 * --------------------------------------------------------------------------
 * Descritores: nulo, código do núcleo, dados do núcleo e - já reservados para
 * as próximas versões - código e dados de espaço de usuário (anel 3).
 * ========================================================================== */
#include "gdt.h"

struct EMPACOTADO descritor_gdt {
    u16 limite_baixo;
    u16 base_baixo;
    u8 base_medio;
    u8 acesso;
    u8 granularidade;
    u8 base_alto;
};

struct EMPACOTADO ponteiro_gdt {
    u16 limite;
    u64 base;
};

static struct descritor_gdt tabela_gdt[5];
static struct ponteiro_gdt ponteiro;

static void definir(int indice, u32 base, u32 limite, u8 acesso, u8 gran)
{
    tabela_gdt[indice].limite_baixo = (u16)(limite & 0xFFFF);
    tabela_gdt[indice].base_baixo = (u16)(base & 0xFFFF);
    tabela_gdt[indice].base_medio = (u8)((base >> 16) & 0xFF);
    tabela_gdt[indice].acesso = acesso;
    tabela_gdt[indice].granularidade = (u8)(((limite >> 16) & 0x0F) | (gran & 0xF0));
    tabela_gdt[indice].base_alto = (u8)((base >> 24) & 0xFF);
}

void gdt_iniciar(void)
{
    definir(0, 0, 0, 0, 0);
    definir(1, 0, 0xFFFFF, 0x9A, 0xA0); /* 0x08: código do núcleo, 64 bits */
    definir(2, 0, 0xFFFFF, 0x92, 0xC0); /* 0x10: dados do núcleo */
    definir(3, 0, 0xFFFFF, 0xFA, 0xA0); /* 0x18: código de usuário (futuro) */
    definir(4, 0, 0xFFFFF, 0xF2, 0xC0); /* 0x20: dados de usuário (futuro) */

    ponteiro.limite = sizeof(tabela_gdt) - 1;
    ponteiro.base = (u64)&tabela_gdt;

    __asm__ volatile(
        "lgdt %0\n"
        "pushq $0x08\n"
        "leaq 1f(%%rip), %%rax\n"
        "pushq %%rax\n"
        "lretq\n"
        "1:\n"
        "movw $0x10, %%ax\n"
        "movw %%ax, %%ds\n"
        "movw %%ax, %%es\n"
        "movw %%ax, %%ss\n"
        "movw %%ax, %%fs\n"
        "movw %%ax, %%gs\n"
        :
        : "m"(ponteiro)
        : "rax", "memory");
}
