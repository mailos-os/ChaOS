#ifndef CHAOS_USER_MONTE_H
#define CHAOS_USER_MONTE_H
#include "../tipos.h"
void *alocar(tamanho_t tamanho);
void *alocar_zero(tamanho_t bytes);
void liberar(void *ptr);
u64 monte_bytes_em_uso(void);
u64 monte_bytes_totais(void);
#endif
