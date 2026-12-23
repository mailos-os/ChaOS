/* ==========================================================================
 * ChaOS / Mailos - Biblioteca gráfica (implementação)
 * ========================================================================== */
#include "grafico.h"
#include "fonte.h"
#include "../lib/texto.h"

superficie_t superficie_criar(u32 *pixels, int largura, int altura, int passo)
{
    superficie_t s;
    s.pixels = pixels;
    s.largura = largura;
    s.altura = altura;
    s.passo = passo;
    s.recorte_ativo = 0;
    s.recorte_x = 0;
    s.recorte_y = 0;
    s.recorte_l = largura;
    s.recorte_a = altura;
    return s;
}

void definir_recorte(superficie_t *s, int x, int y, int largura, int altura)
{
    if (x < 0) {
        largura += x;
        x = 0;
    }
    if (y < 0) {
        altura += y;
        y = 0;
    }
    if (x + largura > s->largura)
        largura = s->largura - x;
    if (y + altura > s->altura)
        altura = s->altura - y;
    if (largura < 0)
        largura = 0;
    if (altura < 0)
        altura = 0;
    s->recorte_ativo = 1;
    s->recorte_x = x;
    s->recorte_y = y;
    s->recorte_l = largura;
    s->recorte_a = altura;
}

void limpar_recorte(superficie_t *s)
{
    s->recorte_ativo = 0;
    s->recorte_x = 0;
    s->recorte_y = 0;
    s->recorte_l = s->largura;
    s->recorte_a = s->altura;
}

static int dentro(superficie_t *s, int x, int y)
{
    if (x < 0 || y < 0 || x >= s->largura || y >= s->altura)
        return 0;
    if (s->recorte_ativo) {
        if (x < s->recorte_x || y < s->recorte_y ||
            x >= s->recorte_x + s->recorte_l || y >= s->recorte_y + s->recorte_a)
            return 0;
    }
    return 1;
}

void desenhar_pixel(superficie_t *s, int x, int y, cor_t cor)
{
    if (cor == COR_TRANSPARENTE)
        return;
    if (dentro(s, x, y))
        s->pixels[(tamanho_t)y * s->passo + x] = cor;
}

void desenhar_pixel_alfa(superficie_t *s, int x, int y, cor_t cor, u8 alfa)
{
    if (!dentro(s, x, y))
        return;
    cor_t *destino = &s->pixels[(tamanho_t)y * s->passo + x];
    *destino = cor_misturar(*destino, cor, alfa);
}

void desenhar_linha(superficie_t *s, int x0, int y0, int x1, int y1, cor_t cor)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int dy = y1 > y0 ? y1 - y0 : y0 - y1;
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int erro = dx - dy;
    for (;;) {
        desenhar_pixel(s, x0, y0, cor);
        if (x0 == x1 && y0 == y1)
            break;
        int e2 = 2 * erro;
        if (e2 > -dy) {
            erro -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            erro += dx;
            y0 += sy;
        }
    }
}

void desenhar_retangulo(superficie_t *s, int x, int y, int largura, int altura, cor_t cor)
{
    if (largura <= 0 || altura <= 0 || cor == COR_TRANSPARENTE)
        return;
    for (int linha = 0; linha < altura; linha++)
        for (int coluna = 0; coluna < largura; coluna++)
            desenhar_pixel(s, x + coluna, y + linha, cor);
}

void desenhar_retangulo_alfa(superficie_t *s, int x, int y, int largura, int altura, cor_t cor, u8 alfa)
{
    if (largura <= 0 || altura <= 0)
        return;
    for (int linha = 0; linha < altura; linha++)
        for (int coluna = 0; coluna < largura; coluna++)
            desenhar_pixel_alfa(s, x + coluna, y + linha, cor, alfa);
}

static int dentro_canto(int px, int py, int cx, int cy, int raio)
{
    int dx = px - cx;
    int dy = py - cy;
    return dx * dx + dy * dy <= raio * raio;
}

void desenhar_retangulo_arredondado_alfa(superficie_t *s, int x, int y, int largura, int altura,
                                        int raio, cor_t cor, u8 alfa)
{
    if (largura <= 0 || altura <= 0)
        return;
    if (raio * 2 > largura)
        raio = largura / 2;
    if (raio * 2 > altura)
        raio = altura / 2;

    for (int linha = 0; linha < altura; linha++) {
        for (int coluna = 0; coluna < largura; coluna++) {
            int dentro_forma = 1;
            int px = x + coluna;
            int py = y + linha;
            if (coluna < raio && linha < raio)
                dentro_forma = dentro_canto(px, py, x + raio, y + raio, raio);
            else if (coluna >= largura - raio && linha < raio)
                dentro_forma = dentro_canto(px, py, x + largura - raio - 1, y + raio, raio);
            else if (coluna < raio && linha >= altura - raio)
                dentro_forma = dentro_canto(px, py, x + raio, y + altura - raio - 1, raio);
            else if (coluna >= largura - raio && linha >= altura - raio)
                dentro_forma = dentro_canto(px, py, x + largura - raio - 1, y + altura - raio - 1, raio);
            if (dentro_forma) {
                if (alfa >= 255)
                    desenhar_pixel(s, px, py, cor);
                else
                    desenhar_pixel_alfa(s, px, py, cor, alfa);
            }
        }
    }
}

void desenhar_retangulo_arredondado(superficie_t *s, int x, int y, int largura, int altura,
                                   int raio, cor_t cor)
{
    desenhar_retangulo_arredondado_alfa(s, x, y, largura, altura, raio, cor, 255);
}

void desenhar_contorno_arredondado(superficie_t *s, int x, int y, int largura, int altura,
                                  int raio, cor_t cor)
{
    if (largura <= 0 || altura <= 0)
        return;
    if (raio * 2 > largura)
        raio = largura / 2;
    if (raio * 2 > altura)
        raio = altura / 2;

    desenhar_linha(s, x + raio, y, x + largura - raio - 1, y, cor);
    desenhar_linha(s, x + raio, y + altura - 1, x + largura - raio - 1, y + altura - 1, cor);
    desenhar_linha(s, x, y + raio, x, y + altura - raio - 1, cor);
    desenhar_linha(s, x + largura - 1, y + raio, x + largura - 1, y + altura - raio - 1, cor);

    /* cantos: arcos de 90 graus desenhados por varredura */
    for (int dy = -raio; dy <= 0; dy++) {
        for (int dx = -raio; dx <= 0; dx++) {
            int d = dx * dx + dy * dy;
            if (d <= raio * raio && d >= (raio - 1) * (raio - 1)) {
                desenhar_pixel(s, x + raio + dx, y + raio + dy, cor);
                desenhar_pixel(s, x + largura - raio - 1 - dx, y + raio + dy, cor);
                desenhar_pixel(s, x + raio + dx, y + altura - raio - 1 - dy, cor);
                desenhar_pixel(s, x + largura - raio - 1 - dx, y + altura - raio - 1 - dy, cor);
            }
        }
    }
}

void desenhar_circulo(superficie_t *s, int cx, int cy, int raio, cor_t cor)
{
    for (int y = -raio; y <= raio; y++)
        for (int x = -raio; x <= raio; x++)
            if (x * x + y * y <= raio * raio)
                desenhar_pixel(s, cx + x, cy + y, cor);
}

void desenhar_circulo_alfa(superficie_t *s, int cx, int cy, int raio, cor_t cor, u8 alfa)
{
    for (int y = -raio; y <= raio; y++)
        for (int x = -raio; x <= raio; x++)
            if (x * x + y * y <= raio * raio)
                desenhar_pixel_alfa(s, cx + x, cy + y, cor, alfa);
}

void desenhar_circulo_contorno(superficie_t *s, int cx, int cy, int raio, cor_t cor)
{
    for (int y = -raio; y <= raio; y++) {
        for (int x = -raio; x <= raio; x++) {
            int d = x * x + y * y;
            if (d <= raio * raio && d >= (raio - 1) * (raio - 1))
                desenhar_pixel(s, cx + x, cy + y, cor);
        }
    }
}

void desenhar_gradiente_vertical(superficie_t *s, int x, int y, int largura, int altura,
                                cor_t topo, cor_t base)
{
    if (altura <= 0)
        return;
    for (int linha = 0; linha < altura; linha++) {
        u8 t = (u8)((linha * 255) / (altura > 1 ? altura - 1 : 1));
        cor_t cor = cor_misturar(topo, base, t);
        desenhar_retangulo(s, x, y + linha, largura, 1, cor);
    }
}

void desenhar_brilho_radial(superficie_t *s, int cx, int cy, int raio, cor_t cor, u8 alfa_max)
{
    for (int dy = -raio; dy <= raio; dy++) {
        for (int dx = -raio; dx <= raio; dx++) {
            int d2 = dx * dx + dy * dy;
            if (d2 > raio * raio)
                continue;
            int fator = raio * raio - d2;
            u8 alfa = (u8)((u32)alfa_max * (u32)fator / (u32)(raio * raio));
            desenhar_pixel_alfa(s, cx + dx, cy + dy, cor, alfa);
        }
    }
}

void desenhar_sombra(superficie_t *s, int x, int y, int largura, int altura, int raio)
{
    desenhar_retangulo_arredondado_alfa(s, x + 4, y + 6, largura, altura, raio, 0xFF000000, 70);
    desenhar_retangulo_arredondado_alfa(s, x + 2, y + 3, largura, altura, raio, 0xFF000000, 45);
    desenhar_retangulo_arredondado_alfa(s, x + 1, y + 1, largura, altura, raio, 0xFF000000, 30);
}

void desenhar_texto(superficie_t *s, int x, int y, const char *texto, cor_t cor, int escala)
{
    desenhar_texto_alfa(s, x, y, texto, cor, escala, 255);
}

void desenhar_texto_alfa(superficie_t *s, int x, int y, const char *texto, cor_t cor, int escala, u8 alfa)
{
    int cursor = x;
    while (*texto) {
        u32 ponto;
        int usado = utf8_decodificar(texto, &ponto);
        texto += usado;
        if (alfa >= 255)
            fonte_desenhar(s, cursor, y, ponto, cor, escala);
        else
            fonte_desenhar_alfa(s, cursor, y, ponto, cor, escala, alfa);
        cursor += fonte_avancar(ponto) * escala;
    }
}

int medir_texto(const char *texto, int escala)
{
    int largura = 0;
    while (*texto) {
        u32 ponto;
        int usado = utf8_decodificar(texto, &ponto);
        texto += usado;
        largura += fonte_avancar(ponto) * escala;
    }
    return largura;
}

int altura_texto(int escala)
{
    return FONTE_ALTURA * escala;
}

cor_t cor_misturar(cor_t fundo, cor_t frente, u8 alfa)
{
    u32 a = alfa;
    u32 inv = 255 - a;

    u32 fr = (frente >> 16) & 0xFF, fg = (frente >> 8) & 0xFF, fb = frente & 0xFF;
    u32 br = (fundo >> 16) & 0xFF, bg = (fundo >> 8) & 0xFF, bb = fundo & 0xFF;

    u32 r = (fr * a + br * inv) / 255;
    u32 g = (fg * a + bg * inv) / 255;
    u32 b = (fb * a + bb * inv) / 255;
    return 0xFF000000u | (r << 16) | (g << 8) | b;
}

cor_t cor_com_alfa(cor_t cor, u8 alfa)
{
    return (cor & 0x00FFFFFFu) | ((u32)alfa << 24);
}

cor_t cor_clarear(cor_t cor, int quantidade)
{
    int r = MIN(255, (int)((cor >> 16) & 0xFF) + quantidade);
    int g = MIN(255, (int)((cor >> 8) & 0xFF) + quantidade);
    int b = MIN(255, (int)(cor & 0xFF) + quantidade);
    return COR_RGB(r, g, b);
}

cor_t cor_escurecer(cor_t cor, int quantidade)
{
    int r = MAX(0, (int)((cor >> 16) & 0xFF) - quantidade);
    int g = MAX(0, (int)((cor >> 8) & 0xFF) - quantidade);
    int b = MAX(0, (int)(cor & 0xFF) - quantidade);
    return COR_RGB(r, g, b);
}
