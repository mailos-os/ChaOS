/* ==========================================================================
 * ChaOS / Mailos - Init do espaço do usuário
 * --------------------------------------------------------------------------
 * Primeiro processo do espaço do usuário. Inicializa o ambiente de usuário
 * e entrega o controle à interface gráfica, que conversa com o núcleo apenas
 * por chamadas de sistema.
 * ========================================================================== */
#include "drivers/video.h"
#include "ui/ui.h"
#include "lib/sys.h"

static void serial(const char *s)
{
    u64 n = 0; while (s[n]) n++;
    sys2(SYS_SERIAL_ESCREVER, (u64)s, n);
}

void usuario_main(void)
{
    serial("[usuario] init: iniciando espaço do usuário\n");
    video_iniciar_usuario();
    ui_iniciar();
    serial("[usuario] init: interface pronta, entrando no loop\n");
    ui_executar();
}
