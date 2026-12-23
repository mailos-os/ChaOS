/* ==========================================================================
 * ChaOS / Mailos - Paginação (tabelas de páginas próprias)
 * ========================================================================== */
#ifndef CHAOS_PAGINACAO_H
#define CHAOS_PAGINACAO_H

#include "../tipos.h"

void paginacao_iniciar(u64 framebuffer, u64 tamanho_framebuffer);
u64 paginacao_espaco_usado(void);

#endif
