#ifndef CHAOS_USER_IO_H
#define CHAOS_USER_IO_H

#include "tipos.h"
#include "lib/sys.h"

/* Espaço do usuário: interrupções são controladas pelo núcleo. */
static inline void desabilitar_interrupcoes(void) { /* no-op no espaço do usuário */ }
static inline void habilitar_interrupcoes(void) { /* no-op no espaço do usuário */ }
static inline void aguardar_interrupcao(void) { sys1(SYS_ESPERAR_MS, 1); }

#endif
