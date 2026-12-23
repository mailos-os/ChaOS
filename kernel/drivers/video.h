/* ==========================================================================
 * ChaOS / Mailos - Driver de vídeo (framebuffer VBE) - núcleo
 * --------------------------------------------------------------------------
 * O núcleo possui o framebuffer e expõe informações/acesso via syscalls.
 * O desenho (UI) acontece no espaço do usuário.
 * ========================================================================== */
#ifndef CHAOS_VIDEO_H
#define CHAOS_VIDEO_H

#include "../tipos.h"

typedef struct {
    u32 *pixels;   /* buffer traseiro (desenho) */
    u32 *tela;     /* framebuffer do hardware */
    int largura;
    int altura;
    int passo;     /* pixels por linha no buffer traseiro */
    int passo_tela;
    u32 bytes_por_pixel;
} video_info_t;

void video_iniciar(u64 endereco, u32 largura, u32 altura, u32 passo_bytes, u32 bits_por_pixel);
video_info_t *video_info(void);
void video_apresentar(void);
void video_apresentar_regiao(int x, int y, int largura, int altura);
u32 video_largura(void);
u32 video_altura(void);

#endif
