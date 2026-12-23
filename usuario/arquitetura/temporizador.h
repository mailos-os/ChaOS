#ifndef CHAOS_USER_TEMPORIZADOR_H
#define CHAOS_USER_TEMPORIZADOR_H
#include "../tipos.h"
u32 temporizador_milisegundos(void);
void temporizador_esperar(u32 ms);
u64 temporizador_uptime_segundos(void);
u64 temporizador_tiques(void);
#endif
