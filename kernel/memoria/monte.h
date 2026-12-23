/* ==========================================================================
 * ChaOS / Mailos - Alocador de memória do núcleo ("monte")
 * ========================================================================== */
#ifndef CHAOS_MONTE_H
#define CHAOS_MONTE_H

#include "../tipos.h"

void monte_iniciar(void);
void *alocar(tamanho_t bytes);
void *alocar_zero(tamanho_t bytes);
void liberar(void *ponteiro);
u64 monte_bytes_em_uso(void);
u64 monte_bytes_totais(void);

#endif
