/* ==========================================================================
 * ChaOS / Mailos - Ícones originais (implementação)
 * --------------------------------------------------------------------------
 * Todos os ícones são formas geométricas desenhadas pelas primitivas do
 * ChaOS: nenhum arquivo de imagem ou ícone de terceiros é usado.
 * ========================================================================== */
#include "icone.h"
#include "../lib/texto.h"

static void desenhar_logo(superficie_t *s, int x, int y, int t, cor_t cor)
{
    int cx = x + t / 2, cy = y + t / 2, r = t * 3 / 8;
    /* anel com abertura no canto superior direito + ponto orbital */
    for (int dy = -r; dy <= r; dy++) {
        for (int dx = -r; dx <= r; dx++) {
            int d = dx * dx + dy * dy;
            if (d <= r * r && d >= (r - 1) * (r - 1)) {
                if (dy < 0 && dx > r / 2)
                    continue;
                desenhar_pixel(s, cx + dx, cy + dy, cor);
            }
        }
    }
    desenhar_circulo(s, cx + r - t / 16, cy - r + t / 16, MAX(1, t / 12), cor);
    desenhar_circulo(s, cx, cy, MAX(1, t / 10), cor);
}


static void desenhar_pasta(superficie_t *s, int x, int y, int t, cor_t cor)
{
    int aba_l = t / 2, aba_a = t / 6;
    desenhar_retangulo_arredondado(s, x + t / 8, y + t / 5, aba_l, aba_a, t / 16, cor);
    desenhar_retangulo_arredondado(s, x + t / 8, y + t / 4, t * 3 / 4, t / 2, t / 10, cor);
    desenhar_retangulo(s, x + t / 8 + 2, y + t / 4 + t / 6, t * 3 / 4 - 4, MAX(1, t / 16),
                       cor_com_alfa(COR_BRANCA, 60));
}

static void desenhar_configuracoes(superficie_t *s, int x, int y, int t, cor_t cor)
{
    int linha_altura = MAX(1, t / 12);
    for (int i = 0; i < 3; i++) {
        int ly = y + t / 4 + i * t / 4;
        desenhar_retangulo_arredondado(s, x + t / 8, ly, t * 3 / 4, linha_altura, linha_altura / 2,
                                      cor_com_alfa(cor, 120));
        int posicao = (i == 0) ? t / 3 : (i == 1 ? t / 2 : t / 4);
        desenhar_circulo(s, x + t / 8 + posicao, ly + linha_altura / 2, MAX(2, t / 10), cor);
    }
}


static void desenhar_notas(superficie_t *s, int x, int y, int t, cor_t cor)
{
    desenhar_retangulo_arredondado_alfa(s, x + t / 5, y + t / 10, t * 3 / 5, t * 4 / 5, t / 12,
                                       cor, 30);
    desenhar_contorno_arredondado(s, x + t / 5, y + t / 10, t * 3 / 5, t * 4 / 5, t / 12, cor);
    for (int i = 0; i < 4; i++)
        desenhar_retangulo(s, x + t / 3, y + t / 4 + i * t / 7, t / 3 - (i % 2) * t / 8,
                           MAX(1, t / 16), cor);
}

static void desenhar_monitor(superficie_t *s, int x, int y, int t, cor_t cor)
{
    int base_y = y + t * 3 / 4;
    int alturas[] = {t / 4, t / 2, t / 3, t * 2 / 5};
    for (int i = 0; i < 4; i++) {
        int bx = x + t / 6 + i * t / 5;
        desenhar_retangulo_arredondado(s, bx, base_y - alturas[i], MAX(2, t / 8), alturas[i],
                                      MAX(1, t / 16), i == 1 ? cor : cor_com_alfa(cor, 110));
    }
    desenhar_retangulo(s, x + t / 8, base_y, t * 3 / 4, MAX(1, t / 14), cor);
}

static void desenhar_sobre(superficie_t *s, int x, int y, int t, cor_t cor)
{
    desenhar_circulo_contorno(s, x + t / 2, y + t / 2, t * 3 / 8, cor);
    desenhar_circulo(s, x + t / 2, y + t / 3, MAX(1, t / 14), cor);
    desenhar_retangulo(s, x + t / 2 - MAX(1, t / 14), y + t / 2, MAX(2, t / 12), t / 4, cor);
}

static void desenhar_relogio(superficie_t *s, int x, int y, int t, cor_t cor)
{
    int cx = x + t / 2, cy = y + t / 2, r = t * 3 / 8;
    desenhar_circulo_contorno(s, cx, cy, r, cor);
    desenhar_linha(s, cx, cy, cx, cy - r / 2, cor);
    desenhar_linha(s, cx, cy, cx + r / 2, cy + r / 4, cor);
}

static void desenhar_desligar(superficie_t *s, int x, int y, int t, cor_t cor)
{
    int cx = x + t / 2, cy = y + t / 2, r = t * 3 / 8;
    for (int a = -60; a <= 240; a += 3) {
        int px = cx + (r * a) / 220;
        int py = cy + (r * a) / 220;
        (void)px;
        (void)py;
    }
    /* arco aberto no topo */
    for (int dy = -r; dy <= r; dy++) {
        for (int dx = -r; dx <= r; dx++) {
            int d = dx * dx + dy * dy;
            if (d <= r * r && d >= (r - 1) * (r - 1) && !(dy < 0 && dx > -r / 3 && dx < r / 3))
                desenhar_pixel(s, cx + dx, cy + dy, cor);
        }
    }
    desenhar_retangulo(s, cx - MAX(1, t / 16), cy - r - t / 10, MAX(2, t / 8), r, cor);
}

static void desenhar_reiniciar(superficie_t *s, int x, int y, int t, cor_t cor)
{
    int cx = x + t / 2, cy = y + t / 2, r = t * 3 / 8;
    for (int dy = -r; dy <= r; dy++) {
        for (int dx = -r; dx <= r; dx++) {
            int d = dx * dx + dy * dy;
            if (d <= r * r && d >= (r - 1) * (r - 1) && !(dx > 0 && dy < 0 && dx > r - r / 3))
                desenhar_pixel(s, cx + dx, cy + dy, cor);
        }
    }
    desenhar_linha(s, cx + r / 2, cy - r, cx + r, cy - r / 2, cor);
    desenhar_linha(s, cx + r / 2, cy - r, cx + r / 4, cy - r / 2, cor);
}

void desenhar_icone(superficie_t *s, int x, int y, int tamanho, int tipo, cor_t cor)
{
    switch (tipo) {
    case ICONE_LOGO: desenhar_logo(s, x, y, tamanho, cor); break;
    case ICONE_MENU: {
        int q = tamanho / 3;
        for (int i = 0; i < 2; i++)
            for (int j = 0; j < 2; j++)
                desenhar_retangulo_arredondado(s, x + tamanho / 6 + j * (q + tamanho / 8),
                                              y + tamanho / 6 + i * (q + tamanho / 8), q, q, q / 3,
                                              cor);
        break;
    }
    case ICONE_ARQUIVOS:
    case ICONE_PASTA: desenhar_pasta(s, x, y, tamanho, cor); break;
    case ICONE_CONFIGURACOES: desenhar_configuracoes(s, x, y, tamanho, cor); break;
    case ICONE_NOTAS:
    case ICONE_DOCUMENTO: desenhar_notas(s, x, y, tamanho, cor); break;
    case ICONE_MONITOR: desenhar_monitor(s, x, y, tamanho, cor); break;
    case ICONE_SOBRE: desenhar_sobre(s, x, y, tamanho, cor); break;
    case ICONE_RELOGIO: desenhar_relogio(s, x, y, tamanho, cor); break;
    case ICONE_DESLIGAR: desenhar_desligar(s, x, y, tamanho, cor); break;
    case ICONE_REINICIAR: desenhar_reiniciar(s, x, y, tamanho, cor); break;
    case ICONE_MINIMIZAR:
        desenhar_retangulo(s, x + tamanho / 4, y + tamanho / 2, tamanho / 2, MAX(1, tamanho / 12), cor);
        break;
    case ICONE_MAXIMIZAR:
        desenhar_contorno_arredondado(s, x + tamanho / 4, y + tamanho / 4, tamanho / 2, tamanho / 2,
                                     2, cor);
        break;
    case ICONE_FECHAR:
        desenhar_linha(s, x + tamanho / 3, y + tamanho / 3, x + 2 * tamanho / 3, y + 2 * tamanho / 3, cor);
        desenhar_linha(s, x + 2 * tamanho / 3, y + tamanho / 3, x + tamanho / 3, y + 2 * tamanho / 3, cor);
        break;
    default: break;
    }
}
