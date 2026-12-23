/* ==========================================================================
 * ChaOS / Mailos - Ícones originais desenhados proceduralmente
 * ========================================================================== */
#ifndef CHAOS_ICONE_H
#define CHAOS_ICONE_H

#include "grafico.h"

enum tipo_icone {
    ICONE_LOGO = 0,
    ICONE_MENU,
    ICONE_ARQUIVOS,
    ICONE_CONFIGURACOES,
    ICONE_NOTAS,
    ICONE_MONITOR,
    ICONE_SOBRE,
    ICONE_RELOGIO,
    ICONE_DESLIGAR,
    ICONE_REINICIAR,
    ICONE_MINIMIZAR,
    ICONE_MAXIMIZAR,
    ICONE_FECHAR,
    ICONE_PASTA,
    ICONE_DOCUMENTO,
    ICONE_SETAS
};

void desenhar_icone(superficie_t *s, int x, int y, int tamanho, int tipo, cor_t cor);

#endif
