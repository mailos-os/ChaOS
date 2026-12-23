/* ==========================================================================
 * ChaOS / Mailos - Inicialização da IDT e despacho de interrupções
 * ========================================================================== */
#include "idt.h"
#include "pic.h"
#include "gdt.h"
#include "../io.h"
#include "../drivers/serial.h"
#include "../lib/texto.h"

struct EMPACOTADO entrada_idt {
    u16 offset_baixo;
    u16 seletor;
    u8 ist;
    u8 atributos;
    u16 offset_medio;
    u32 offset_alto;
    u32 reservado;
};

struct EMPACOTADO ponteiro_idt {
    u16 limite;
    u64 base;
};

static struct entrada_idt tabela_idt[256];
static tratador_irq_t tratadores_irq[16];

extern void syscall_tratar(registradores_t *r);

/* Lista de vetores gerados em isr.asm */
#define LISTA_ISR(X)                                                                      \
    X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7) X(8) X(9) X(10) X(11) X(12) X(13) X(14) X(15) \
    X(16) X(17) X(18) X(19) X(20) X(21) X(22) X(23) X(24) X(25) X(26) X(27) X(28) X(29)   \
    X(30) X(31) X(32) X(33) X(34) X(35) X(36) X(37) X(38) X(39) X(40) X(41) X(42) X(43)   \
    X(44) X(45) X(46) X(47)

#define DECLARAR(n) extern void isr##n(void);
LISTA_ISR(DECLARAR)
extern void isr128(void);

void idt_definir_vetor(int numero, void (*funcao)(void), u8 nivel)
{
    if (numero < 0 || numero > 255)
        return;
    u64 endereco = (u64)funcao;
    tabela_idt[numero].offset_baixo = (u16)(endereco & 0xFFFF);
    tabela_idt[numero].seletor = 0x08;
    tabela_idt[numero].ist = 0;
    tabela_idt[numero].atributos = (u8)(0x8E | ((nivel & 3) << 5));
    tabela_idt[numero].offset_medio = (u16)((endereco >> 16) & 0xFFFF);
    tabela_idt[numero].offset_alto = (u32)(endereco >> 32);
    tabela_idt[numero].reservado = 0;
}

void irq_registrar(int irq, tratador_irq_t funcao)
{
    if (irq >= 0 && irq < 16)
        tratadores_irq[irq] = funcao;
}

void idt_iniciar(void)
{
    memoria_preencher(tabela_idt, 0, sizeof(tabela_idt));
    memoria_preencher(tratadores_irq, 0, sizeof(tratadores_irq));

    static const struct {
        u16 numero;
        void (*funcao)(void);
    } vetores[] = {
#define ENTRADA(n) {n, isr##n},
        LISTA_ISR(ENTRADA)
#undef ENTRADA
        {128, isr128},
    };

    for (tamanho_t i = 0; i < sizeof(vetores) / sizeof(vetores[0]); i++)
        idt_definir_vetor(vetores[i].numero, vetores[i].funcao, vetores[i].numero == 128 ? 3 : 0);

    struct ponteiro_idt ponteiro = {sizeof(tabela_idt) - 1, (u64)&tabela_idt};
    __asm__ volatile("lidt %0" : : "m"(ponteiro));

    pic_remapear();
    for (u8 i = 0; i < 16; i++)
        pic_mascarar(i);
}

void tratar_interrupcao(registradores_t *r)
{
    if (r->numero == 128) {
        syscall_tratar(r);
        return;
    }

    if (r->numero >= 32 && r->numero < 48) {
        u32 irq = (u32)(r->numero - 32);
        if (tratadores_irq[irq])
            tratadores_irq[irq](r);
        pic_confirmar((u8)irq);
        return;
    }

    desabilitar_interrupcoes();
    if (r->numero == 14) {
        serial_printf("\n[FALHA FATAL] erro de pagina no endereco %p (rip=%p, erro=%p)\n",
                      (void *)ler_cr2(), (void *)r->rip, (void *)r->erro);
    } else {
        serial_printf("\n[FALHA FATAL] excecao %u (erro=%p) em rip=%p\n",
                      (u32)r->numero, (void *)r->erro, (void *)r->rip);
    }
    serial_printf("O ChaOS foi interrompido. Reinicie o emulador.\n");
    for (;;)
        aguardar_interrupcao();
}
