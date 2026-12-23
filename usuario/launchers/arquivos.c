/* Launcher standalone do aplicativo Arquivos */
#include "../drivers/video.h"
#include "../ui/ui.h"
#include "../ui/apps/apps.h"
#include "../lib/sys.h"

static void serial(const char *s) { u64 n=0; while(s[n]) n++; sys2(SYS_SERIAL_ESCREVER,(u64)s,n); }

void usuario_main(void)
{
    serial("[app] arquivos: iniciando\n");
    video_iniciar_usuario();
    ui_iniciar();
    ui_abrir_app(&app_arquivos);
    ui_executar();
}
