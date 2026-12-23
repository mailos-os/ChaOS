/* ==========================================================================
 * ChaOS / Mailos - Temporizador programável (PIT 8253/8254)
 * ========================================================================== */
#ifndef CHAOS_TEMPORIZADOR_H
#define CHAOS_TEMPORIZADOR_H

#include "../tipos.h"

#define TEMPORIZADOR_FREQUENCIA 100 /* interrupções por segundo */

void temporizador_iniciar(void);
u64 temporizador_tiques(void);
u64 temporizador_uptime_segundos(void);
void temporizador_aguardar_ms(u32 milissegundos);

#endif
