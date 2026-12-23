/* ==========================================================================
 * ChaOS / Mailos - Lista de aplicativos instalados
 * ========================================================================== */
#include "apps.h"

static const aplicativo_t *const aplicativos[] = {
    &app_arquivos,
    &app_configuracoes,
    &app_notas,
    &app_monitor,
};

const aplicativo_t *const *aplicativos_disponiveis(int *quantidade)
{
    *quantidade = (int)(sizeof(aplicativos) / sizeof(aplicativos[0]));
    return aplicativos;
}
