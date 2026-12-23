/* ==========================================================================
 * ChaOS / Mailos - Biblioteca de texto e memória
 * ========================================================================== */
#ifndef CHAOS_TEXTO_H
#define CHAOS_TEXTO_H

#include "../tipos.h"

tamanho_t texto_tamanho(const char *texto);
int texto_comparar(const char *a, const char *b);
int texto_comparar_n(const char *a, const char *b, tamanho_t n);
char *texto_copiar(char *destino, const char *origem);
char *texto_copiar_n(char *destino, const char *origem, tamanho_t n);
char *texto_concatenar(char *destino, const char *origem);
char *texto_procurar(const char *texto, char caractere);
char *texto_procurar_sub(const char *texto, const char *sub);
char *texto_ultima_barra(const char *caminho);

void *memoria_copiar(void *destino, const void *origem, tamanho_t n);
void *memoria_mover(void *destino, const void *origem, tamanho_t n);
void *memoria_preencher(void *destino, int valor, tamanho_t n);


/* Converte um caractere UTF-8 em ponto de código. Retorna os bytes usados. */
int utf8_decodificar(const char *texto, u32 *ponto);

#endif
