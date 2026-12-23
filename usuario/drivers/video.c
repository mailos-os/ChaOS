#include "video.h"
#include "../lib/sys.h"
#include "../lib/texto.h"

static superficie_t trasero;
static superficie_t tela;

void video_iniciar_usuario(void)
{
    syscall_fb_info_t info;
    memoria_preencher(&info, 0, sizeof(info));
    sys1(SYS_FB_INFO, (u64)&info);
    trasero = superficie_criar((u32 *)(u64)info.endereco, (int)info.largura, (int)info.altura, (int)info.passo);
    tela = trasero;
    limpar_recorte(&trasero);
}

superficie_t *video_trasero(void) { return &trasero; }
superficie_t *video_tela(void) { return &tela; }

void video_apresentar(void)
{
    sys_chamar(SYS_FB_APRESENTAR, 0, 0, 0, 0, 0);
}

void video_apresentar_regiao(int x, int y, int largura, int altura)
{
    sys4(SYS_FB_APRESENTAR_REGIAO, (u64)x, (u64)y, (u64)largura, (u64)altura);
}

u32 video_largura(void) { return (u32)trasero.largura; }
u32 video_altura(void) { return (u32)trasero.altura; }
