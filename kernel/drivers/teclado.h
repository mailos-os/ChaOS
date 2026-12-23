/* ==========================================================================
 * ChaOS / Mailos - Driver de teclado PS/2
 * ========================================================================== */
#ifndef CHAOS_TECLADO_H
#define CHAOS_TECLADO_H

#include "../tipos.h"

enum teclas_especiais {
    TECLA_VAZIA = 0,
    TECLA_ESCAPE = 0x1B,
    TECLA_ENTER = '\n',
    TECLA_TAB = '\t',
    TECLA_BACKSPACE = '\b',
    TECLA_ESQUERDA = 0x100,
    TECLA_DIREITA,
    TECLA_CIMA,
    TECLA_BAIXO,
    TECLA_DELETE,
    TECLA_HOME,
    TECLA_FIM,
    TECLA_F1,
    TECLA_F2,
    TECLA_F3,
    TECLA_F4,
    TECLA_F5,
    TECLA_F6,
    TECLA_F7,
    TECLA_F8,
    TECLA_F9,
    TECLA_F10,
    TECLA_F11,
    TECLA_F12
};

typedef struct {
    u32 codigo;   /* caractere ASCII ou código especial */
    u8 pressionada;
    u8 shift;
    u8 ctrl;
    u8 alt;
} evento_tecla_t;

void teclado_iniciar(void);
int teclado_ler_evento(evento_tecla_t *evento);
u8 teclado_shift_pressionado(void);
u8 teclado_ctrl_pressionado(void);

#endif
