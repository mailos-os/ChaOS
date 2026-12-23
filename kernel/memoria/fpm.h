/* ==========================================================================
 * ChaOS / Mailos - Gerenciador de páginas físicas (FPM)
 * ========================================================================== */
#ifndef CHAOS_FPM_H
#define CHAOS_FPM_H

#include "../tipos.h"

#define TAMANHO_PAGINA 4096

void fpm_iniciar(const void *mapa, u32 quantidade, u64 fim_do_nucleo);
u64 fpm_alocar_pagina(void);
u64 fpm_alocar_intervalo(u64 paginas);
void fpm_liberar_pagina(u64 endereco);
void fpm_liberar_intervalo(u64 endereco, u64 paginas);
u64 fpm_paginas_livres(void);
u64 fpm_paginas_totais(void);

#endif
