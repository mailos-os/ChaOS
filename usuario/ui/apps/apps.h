/* ==========================================================================
 * ChaOS / Mailos - Registro de aplicativos
 * ========================================================================== */
#ifndef CHAOS_APPS_H
#define CHAOS_APPS_H

#include "../ui.h"

extern const aplicativo_t app_arquivos;
extern const aplicativo_t app_configuracoes;
extern const aplicativo_t app_notas;
extern const aplicativo_t app_monitor;

const aplicativo_t *const *aplicativos_disponiveis(int *quantidade);

/* apoio para salvar notas via seletor de arquivos */
void notas_salvar_no_diretorio(janela_t *j, const char *diretorio);
void arquivos_marcar_sujo(void);

#endif
