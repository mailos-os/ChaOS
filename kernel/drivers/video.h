/* ==========================================================================
 * ChaOS / Mailos - Driver de vídeo (framebuffer VBE)
 * ========================================================================== */
#ifndef CHAOS_VIDEO_H
#define CHAOS_VIDEO_H

#include "../tipos.h"
#include "../ui/grafico.h"

typedef struct {
    superficie_t tela;      /* superfície visível (framebuffer do hardware) */
    superficie_t trasero;   /* buffer traseiro (desenho antes de exibir) */
    u64 endereco_fisico;
    u32 bytes_por_pixel;
    u32 passo_bytes;
} video_t;

void video_iniciar(u64 endereco, u32 largura, u32 altura, u32 passo_bytes, u32 bits_por_pixel);
superficie_t *video_trasero(void);
superficie_t *video_tela(void);
void video_apresentar(void);
void video_apresentar_regiao(int x, int y, int largura, int altura);
u32 video_largura(void);
u32 video_altura(void);

#endif
