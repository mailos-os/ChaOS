/* ==========================================================================
 * ChaOS / Mailos - Driver de mouse PS/2
 * ========================================================================== */
#ifndef CHAOS_MOUSE_H
#define CHAOS_MOUSE_H

#include "../tipos.h"

typedef struct {
    int x;
    int y;
    u8 botoes; /* bit 0 = esquerdo, 1 = direito, 2 = meio */
} estado_mouse_t;

typedef struct {
    int x;
    int y;
    u8 botao;
    u8 pressionado;
} evento_mouse_t;

void mouse_iniciar(void);
void mouse_definir_limites(int largura, int altura);
void mouse_definir_sensibilidade(int valor);
int mouse_sensibilidade(void);
estado_mouse_t mouse_estado(void);
int mouse_ler_evento(evento_mouse_t *evento);

#endif
