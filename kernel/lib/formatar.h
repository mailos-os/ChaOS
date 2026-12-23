/* ==========================================================================
 * ChaOS / Mailos - Formatação de texto (estilo printf, sem dependências)
 * ========================================================================== */
#ifndef CHAOS_FORMATAR_H
#define CHAOS_FORMATAR_H

#include "../tipos.h"

/* Formata em "saida" (no máximo "max" bytes, incluindo o terminador).
 * Especificadores: %s %c %d %i %u %x %X %p %% e o modificador %l (64 bits). */
int formatar(char *saida, tamanho_t max, const char *formato, ...);

/* Versão interna usada pelo formatador e por outros módulos. */
int formatar_lista(char *saida, tamanho_t max, const char *formato, __builtin_va_list args);

#endif
