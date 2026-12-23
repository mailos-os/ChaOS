/* ==========================================================================
 * ChaOS / Mailos - Temporizador do sistema (PIT, 100 Hz)
 * ========================================================================== */
#include "temporizador.h"
#include "idt.h"
#include "pic.h"
#include "../io.h"

#define PORTA_CANAL0 0x40
#define PORTA_COMANDO 0x43
#define FREQUENCIA_BASE 1193182

static volatile u64 tiques;

static void ao_temporizar(registradores_t *r)
{
    (void)r;
    tiques++;
}

void temporizador_iniciar(void)
{
    u32 divisor = FREQUENCIA_BASE / TEMPORIZADOR_FREQUENCIA;

    saida_porta8(PORTA_COMANDO, 0x36); /* canal 0, modo 3, acesso 16 bits */
    saida_porta8(PORTA_CANAL0, (u8)(divisor & 0xFF));
    saida_porta8(PORTA_CANAL0, (u8)((divisor >> 8) & 0xFF));

    irq_registrar(0, ao_temporizar);
    pic_desmascarar(0);
}

u64 temporizador_tiques(void)
{
    return tiques;
}

u64 temporizador_uptime_segundos(void)
{
    return tiques / TEMPORIZADOR_FREQUENCIA;
}

void temporizador_aguardar_ms(u32 milissegundos)
{
    u64 alvo = tiques + ((u64)milissegundos * TEMPORIZADOR_FREQUENCIA) / 1000;
    while (tiques < alvo)
        aguardar_interrupcao();
}
