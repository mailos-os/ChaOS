/* ==========================================================================
 * ChaOS / Mailos - Driver de vídeo
 * --------------------------------------------------------------------------
 * Usa o framebuffer linear configurado pelo carregador (VBE) e mantém um
 * buffer traseiro na memória do núcleo para desenho sem cintilação.
 * ========================================================================== */
#include "video.h"
#include "../memoria/monte.h"
#include "../lib/texto.h"

static video_t dispositivo;

void video_iniciar(u64 endereco, u32 largura, u32 altura, u32 passo_bytes, u32 bits_por_pixel)
{
    dispositivo.endereco_fisico = endereco;
    dispositivo.bytes_por_pixel = bits_por_pixel / 8;
    dispositivo.passo_bytes = passo_bytes;
    dispositivo.tela = superficie_criar((u32 *)endereco, (int)largura, (int)altura,
                                        (int)(passo_bytes / (bits_por_pixel / 8)));

    u32 *buffer = alocar((tamanho_t)largura * altura * sizeof(u32));
    if (buffer) {
        dispositivo.trasero = superficie_criar(buffer, (int)largura, (int)altura, (int)largura);
    } else {
        /* sem memória para o buffer traseiro: desenha direto na tela */
        dispositivo.trasero = dispositivo.tela;
    }
    limpar_recorte(&dispositivo.trasero);
    limpar_recorte(&dispositivo.tela);
}

superficie_t *video_trasero(void)
{
    return &dispositivo.trasero;
}

superficie_t *video_tela(void)
{
    return &dispositivo.tela;
}

void video_apresentar(void)
{
    if (dispositivo.trasero.pixels == dispositivo.tela.pixels)
        return;
    for (int y = 0; y < dispositivo.trasero.altura; y++) {
        u32 *origem = dispositivo.trasero.pixels + (tamanho_t)y * dispositivo.trasero.passo;
        u32 *destino = dispositivo.tela.pixels + (tamanho_t)y * dispositivo.tela.passo;
        memoria_copiar(destino, origem, (tamanho_t)dispositivo.trasero.largura * sizeof(u32));
    }
}

/* Copia apenas uma região do buffer traseiro para a tela (usada pelo cursor,
 * evitando redesenhar e copiar a tela inteira a cada movimento do mouse). */
void video_apresentar_regiao(int x, int y, int largura, int altura)
{
    if (dispositivo.trasero.pixels == dispositivo.tela.pixels)
        return;

    if (x < 0) {
        largura += x;
        x = 0;
    }
    if (y < 0) {
        altura += y;
        y = 0;
    }
    if (x + largura > dispositivo.tela.largura)
        largura = dispositivo.tela.largura - x;
    if (y + altura > dispositivo.tela.altura)
        altura = dispositivo.tela.altura - y;
    if (largura <= 0 || altura <= 0)
        return;

    for (int linha = 0; linha < altura; linha++) {
        u32 *origem = dispositivo.trasero.pixels +
                      (tamanho_t)(y + linha) * dispositivo.trasero.passo + x;
        u32 *destino = dispositivo.tela.pixels +
                       (tamanho_t)(y + linha) * dispositivo.tela.passo + x;
        memoria_copiar(destino, origem, (tamanho_t)largura * sizeof(u32));
    }
}

u32 video_largura(void)
{
    return (u32)dispositivo.tela.largura;
}

u32 video_altura(void)
{
    return (u32)dispositivo.tela.altura;
}
