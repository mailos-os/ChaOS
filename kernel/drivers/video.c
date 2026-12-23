/* ==========================================================================
 * ChaOS / Mailos - Driver de vídeo (núcleo)
 * ========================================================================== */
#include "video.h"
#include "../memoria/monte.h"
#include "../lib/texto.h"

static video_info_t vi;

void video_iniciar(u64 endereco, u32 largura, u32 altura, u32 passo_bytes, u32 bits_por_pixel)
{
    vi.tela = (u32 *)endereco;
    vi.largura = (int)largura;
    vi.altura = (int)altura;
    vi.bytes_por_pixel = bits_por_pixel / 8;
    vi.passo_tela = (int)(passo_bytes / vi.bytes_por_pixel);
    vi.passo = (int)largura;

    /* Diagnóstico: pinta direto no LFB (confirma que o framebuffer aparece). */
    for (int y = 0; y < vi.altura; y++) {
        u32 *linha = vi.tela + (tamanho_t)y * vi.passo_tela;
        u32 cor = 0xFF103828;
        if (y < vi.altura / 3) cor = 0xFF1E6A4A;
        else if (y < vi.altura * 2 / 3) cor = 0xFF0E2A20;
        linha[0] = cor; linha[1] = cor; linha[2] = cor;
        for (int x = 0; x < vi.largura; x++) linha[x] = cor;
    }

    u32 *buffer = alocar((tamanho_t)largura * altura * sizeof(u32));
    if (buffer) {
        vi.pixels = buffer;
        for (u32 _i = 0; _i < (u32)largura * (u32)altura; _i++) buffer[_i] = 0xFF103828;
    } else {
        /* sem memória para o buffer traseiro: desenha direto na tela */
        vi.pixels = vi.tela;
        vi.passo = vi.passo_tela;
    }
}

video_info_t *video_info(void) { return &vi; }

void video_apresentar(void)
{
    if (vi.pixels == vi.tela)
        return;
    for (int y = 0; y < vi.altura; y++) {
        u32 *origem = vi.pixels + (tamanho_t)y * vi.passo;
        u32 *destino = vi.tela + (tamanho_t)y * vi.passo_tela;
        memoria_copiar(destino, origem, (tamanho_t)vi.largura * sizeof(u32));
    }
}

void video_apresentar_regiao(int x, int y, int largura, int altura)
{
    if (vi.pixels == vi.tela)
        return;
    if (x < 0) { largura += x; x = 0; }
    if (y < 0) { altura += y; y = 0; }
    if (x + largura > vi.largura) largura = vi.largura - x;
    if (y + altura > vi.altura) altura = vi.altura - y;
    if (largura <= 0 || altura <= 0) return;
    for (int linha = 0; linha < altura; linha++) {
        u32 *origem = vi.pixels + (tamanho_t)(y + linha) * vi.passo + x;
        u32 *destino = vi.tela + (tamanho_t)(y + linha) * vi.passo_tela + x;
        memoria_copiar(destino, origem, (tamanho_t)largura * sizeof(u32));
    }
}

u32 video_largura(void) { return (u32)vi.largura; }
u32 video_altura(void) { return (u32)vi.altura; }
