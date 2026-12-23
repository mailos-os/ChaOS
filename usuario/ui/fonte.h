/* ==========================================================================
 * ChaOS / Mailos - Fonte bitmap própria
 * --------------------------------------------------------------------------
 * Desenho original de 5x7 pixels em célula de 8 de altura, com acentuação
 * do português composta a partir dos glifos base (agudo, grave, circunflexo,
 * til, cedilha).
 * ========================================================================== */
#ifndef CHAOS_FONTE_H
#define CHAOS_FONTE_H

#include "grafico.h"

#define FONTE_ALTURA 8

void fonte_iniciar(void);
int fonte_avancar(u32 codigo);
void fonte_desenhar(superficie_t *s, int x, int y, u32 codigo, u32 cor, int escala);
void fonte_desenhar_alfa(superficie_t *s, int x, int y, u32 codigo, u32 cor, int escala, u8 alfa);

#endif
