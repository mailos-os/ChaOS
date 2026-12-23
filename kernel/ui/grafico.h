/* ==========================================================================
 * ChaOS / Mailos - Biblioteca gráfica (desenho em superfícies de pixels)
 * --------------------------------------------------------------------------
 * Toda a interface é desenhada por estas primitivas próprias: retângulos,
 * cantos arredondados, linhas, círculos, gradientes, sombras com transparência
 * e texto. As cores são 0xAARRGGBB.
 * ========================================================================== */
#ifndef CHAOS_GRAFICO_H
#define CHAOS_GRAFICO_H

#include "../tipos.h"

typedef u32 cor_t;

#define COR_RGB(r, g, b) ((cor_t)(0xFF000000u | ((u32)(r) << 16) | ((u32)(g) << 8) | (u32)(b)))
#define COR_ARGB(a, r, g, b) \
    ((cor_t)(((u32)(a) << 24) | ((u32)(r) << 16) | ((u32)(g) << 8) | (u32)(b)))
#define COR_TRANSPARENTE 0x00000000u
#define COR_PRETA 0xFF000000u
#define COR_BRANCA 0xFFFFFFFFu

typedef struct {
    u32 *pixels;
    int largura;
    int altura;
    int passo; /* distância entre linhas, em pixels */

    int recorte_ativo;
    int recorte_x, recorte_y, recorte_l, recorte_a;
} superficie_t;

superficie_t superficie_criar(u32 *pixels, int largura, int altura, int passo);

void definir_recorte(superficie_t *s, int x, int y, int largura, int altura);
void limpar_recorte(superficie_t *s);

void desenhar_pixel(superficie_t *s, int x, int y, cor_t cor);
void desenhar_pixel_alfa(superficie_t *s, int x, int y, cor_t cor, u8 alfa);
void desenhar_linha(superficie_t *s, int x0, int y0, int x1, int y1, cor_t cor);
void desenhar_retangulo(superficie_t *s, int x, int y, int largura, int altura, cor_t cor);
void desenhar_retangulo_alfa(superficie_t *s, int x, int y, int largura, int altura, cor_t cor, u8 alfa);
void desenhar_retangulo_arredondado(superficie_t *s, int x, int y, int largura, int altura, int raio, cor_t cor);
void desenhar_retangulo_arredondado_alfa(superficie_t *s, int x, int y, int largura, int altura,
                                        int raio, cor_t cor, u8 alfa);
void desenhar_contorno_arredondado(superficie_t *s, int x, int y, int largura, int altura,
                                  int raio, cor_t cor);
void desenhar_circulo(superficie_t *s, int cx, int cy, int raio, cor_t cor);
void desenhar_circulo_alfa(superficie_t *s, int cx, int cy, int raio, cor_t cor, u8 alfa);
void desenhar_circulo_contorno(superficie_t *s, int cx, int cy, int raio, cor_t cor);
void desenhar_gradiente_vertical(superficie_t *s, int x, int y, int largura, int altura,
                                cor_t topo, cor_t base);
void desenhar_brilho_radial(superficie_t *s, int cx, int cy, int raio, cor_t cor, u8 alfa_max);
void desenhar_sombra(superficie_t *s, int x, int y, int largura, int altura, int raio);
void desenhar_texto(superficie_t *s, int x, int y, const char *texto, cor_t cor, int escala);
void desenhar_texto_alfa(superficie_t *s, int x, int y, const char *texto, cor_t cor, int escala, u8 alfa);
int medir_texto(const char *texto, int escala);
int altura_texto(int escala);

cor_t cor_misturar(cor_t fundo, cor_t frente, u8 alfa);
cor_t cor_com_alfa(cor_t cor, u8 alfa);
cor_t cor_clarear(cor_t cor, int quantidade);
cor_t cor_escurecer(cor_t cor, int quantidade);

#endif
