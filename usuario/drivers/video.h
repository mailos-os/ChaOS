/* Espaço do usuário - acesso ao vídeo via syscalls */
#ifndef CHAOS_USER_VIDEO_H
#define CHAOS_USER_VIDEO_H

#include "../tipos.h"
#include "../ui/grafico.h"

void video_iniciar_usuario(void);
superficie_t *video_trasero(void);
superficie_t *video_tela(void);
void video_apresentar(void);
void video_apresentar_regiao(int x, int y, int largura, int altura);
u32 video_largura(void);
u32 video_altura(void);

#endif
