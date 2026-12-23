/* ==========================================================================
 * ChaOS / Mailos - Controlador de interrupções programável (PIC 8259)
 * --------------------------------------------------------------------------
 * Remapeia as IRQs do hardware para os vetores 32..47, fora das exceções da
 * CPU, e oferece o envio do sinal de fim de interrupção (EOI).
 * ========================================================================== */
#include "pic.h"
#include "../io.h"

#define PIC1 0x20
#define PIC2 0xA0
#define PIC1_COMANDO PIC1
#define PIC1_DADOS (PIC1 + 1)
#define PIC2_COMANDO PIC2
#define PIC2_DADOS (PIC2 + 1)
#define DESLOCAMENTO 0x20

void pic_remapear(void)
{
    /* salva as máscaras atuais */
    u8 mascara1 = entrada_porta8(PIC1_DADOS);
    u8 mascara2 = entrada_porta8(PIC2_DADOS);

    /* inicia a sequência de inicialização (ICW1) */
    saida_porta8(PIC1_COMANDO, 0x11);
    saida_porta8(PIC2_COMANDO, 0x11);

    /* vetores base (ICW2) */
    saida_porta8(PIC1_DADOS, DESLOCAMENTO);
    saida_porta8(PIC2_DADOS, DESLOCAMENTO + 8);

    /* ligação mestre/escravo (ICW3) */
    saida_porta8(PIC1_DADOS, 0x04);
    saida_porta8(PIC2_DADOS, 0x02);

    /* modo 8086 (ICW4) */
    saida_porta8(PIC1_DADOS, 0x01);
    saida_porta8(PIC2_DADOS, 0x01);

    /* restaura máscaras */
    saida_porta8(PIC1_DADOS, mascara1);
    saida_porta8(PIC2_DADOS, mascara2);
}

void pic_desmascarar(u8 irq)
{
    u16 porta = irq < 8 ? PIC1_DADOS : PIC2_DADOS;
    u8 bit = (u8)(irq < 8 ? irq : irq - 8);
    u8 valor = entrada_porta8(porta);
    saida_porta8(porta, (u8)(valor & ~(1 << bit)));

    /* IRQs do escravo dependem da cascata (IRQ2) no mestre */
    if (irq >= 8) {
        valor = entrada_porta8(PIC1_DADOS);
        saida_porta8(PIC1_DADOS, (u8)(valor & ~(1 << 2)));
    }
}

void pic_mascarar(u8 irq)
{
    u16 porta = irq < 8 ? PIC1_DADOS : PIC2_DADOS;
    u8 bit = (u8)(irq < 8 ? irq : irq - 8);
    u8 valor = entrada_porta8(porta);
    saida_porta8(porta, (u8)(valor | (1 << bit)));
}

void pic_confirmar(u8 irq)
{
    if (irq >= 8)
        saida_porta8(PIC2_COMANDO, 0x20);
    saida_porta8(PIC1_COMANDO, 0x20);
}
