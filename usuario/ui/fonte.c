/* ==========================================================================
 * ChaOS / Mailos - Fonte bitmap própria (implementação)
 * --------------------------------------------------------------------------
 * Cada glifo ASCII é desenhado aqui como arte de 5 colunas por 7 linhas.
 * Os caracteres acentuados do português são compostos: o glifo base é
 * deslocado uma linha para baixo e o acento é desenhado na linha superior.
 * ========================================================================== */
#include "fonte.h"
#include "grafico.h"

#define LARGURA_GLIFO 5
#define ALTURA_GLIFO 7
#define AVANCO 6

enum tipo_acento {
    SEM_ACENTO = 0,
    ACENTO_AGUDO,
    ACENTO_GRAVE,
    ACENTO_CIRCUNFLEXO,
    ACENTO_TILDE,
    ACENTO_CEDILHA
};

typedef struct {
    u32 codigo;
    char base;
    u8 acento;
} composicao_t;

static const composicao_t composicoes[] = {
    {0x00E1, 'a', ACENTO_AGUDO},      {0x00E0, 'a', ACENTO_GRAVE},
    {0x00E2, 'a', ACENTO_CIRCUNFLEXO}, {0x00E3, 'a', ACENTO_TILDE},
    {0x00E9, 'e', ACENTO_AGUDO},      {0x00EA, 'e', ACENTO_CIRCUNFLEXO},
    {0x00ED, 'i', ACENTO_AGUDO},      {0x00F3, 'o', ACENTO_AGUDO},
    {0x00F4, 'o', ACENTO_CIRCUNFLEXO}, {0x00F5, 'o', ACENTO_TILDE},
    {0x00FA, 'u', ACENTO_AGUDO},      {0x00E7, 'c', ACENTO_CEDILHA},
    {0x00C1, 'A', ACENTO_AGUDO},      {0x00C0, 'A', ACENTO_GRAVE},
    {0x00C2, 'A', ACENTO_CIRCUNFLEXO}, {0x00C3, 'A', ACENTO_TILDE},
    {0x00C9, 'E', ACENTO_AGUDO},      {0x00CA, 'E', ACENTO_CIRCUNFLEXO},
    {0x00CD, 'I', ACENTO_AGUDO},      {0x00D3, 'O', ACENTO_AGUDO},
    {0x00D4, 'O', ACENTO_CIRCUNFLEXO}, {0x00D5, 'O', ACENTO_TILDE},
    {0x00DA, 'U', ACENTO_AGUDO},      {0x00C7, 'C', ACENTO_CEDILHA},
};

/* Arte dos glifos ASCII 32..126: 7 linhas de 5 colunas separadas por '/' */
static const char *const arte[] = {
    "...../...../...../...../...../...../.....", /*   */
    "..#../..#../..#../..#../..#../...../..#..", /* ! */
    ".#.#./.#.#./...../...../...../...../.....", /* " */
    ".#.#./.#.#./#####/.#.#./#####/.#.#./.#.#.", /* # */
    "..#../.####/#.#../.###./..#.#/####./..#..", /* $ */
    "##..#/##.#./...#./..#../.#.../.#.##/#..##", /* % */
    ".##../#..#./#.#../.#.../#.#.#/#..#./.##.#", /* & */
    "..#../..#../...../...../...../...../.....", /* ' */
    "...#./..#../.#.../.#.../.#.../..#../...#.", /* ( */
    ".#.../..#../...#./...#./...#./..#../.#...", /* ) */
    "...../..#../#.#.#/.###./#.#.#/..#../.....", /* * */
    "...../..#../..#../#####/..#../..#../.....", /* + */
    "...../...../...../...../...../..#../.#...", /* , */
    "...../...../...../#####/...../...../.....", /* - */
    "...../...../...../...../...../...../..#..", /* . */
    "....#/....#/...#./..#../.#.../#..../#....", /* / */
    ".###./#...#/#..##/#.#.#/##..#/#...#/.###.", /* 0 */
    "..#../.##../..#../..#../..#../..#../.###.", /* 1 */
    ".###./#...#/....#/...#./..#../.#.../#####", /* 2 */
    "#####/...#./..#../...#./....#/#...#/.###.", /* 3 */
    "...#./..##./.#.#./#..#./#####/...#./...#.", /* 4 */
    "#####/#..../####./....#/....#/#...#/.###.", /* 5 */
    "..##./.#.../#..../####./#...#/#...#/.###.", /* 6 */
    "#####/....#/...#./..#../.#.../.#.../.#...", /* 7 */
    ".###./#...#/#...#/.###./#...#/#...#/.###.", /* 8 */
    ".###./#...#/#...#/.####/....#/...#./.##..", /* 9 */
    "...../...../..#../...../...../..#../.....", /* : */
    "...../...../..#../...../...../..#../.#...", /* ; */
    "...#./..#../.#.../#..../.#.../..#../...#.", /* < */
    "...../...../#####/...../#####/...../.....", /* = */
    ".#.../..#../...#./....#/...#./..#../.#...", /* > */
    ".###./#...#/....#/...#./..#../...../..#..", /* ? */
    ".###./#...#/#.###/#.#.#/#.###/#..../.###.", /* @ */
    "..#../.#.#./#...#/#...#/#####/#...#/#...#", /* A */
    "####./#...#/#...#/####./#...#/#...#/####.", /* B */
    ".###./#...#/#..../#..../#..../#...#/.###.", /* C */
    "####./#...#/#...#/#...#/#...#/#...#/####.", /* D */
    "#####/#..../#..../####./#..../#..../#####", /* E */
    "#####/#..../#..../####./#..../#..../#....", /* F */
    ".###./#...#/#..../#.###/#...#/#...#/.###.", /* G */
    "#...#/#...#/#...#/#####/#...#/#...#/#...#", /* H */
    ".###./..#../..#../..#../..#../..#../.###.", /* I */
    "..###/...#./...#./...#./...#./#..#./.##..", /* J */
    "#...#/#..#./#.#../##.../#.#../#..#./#...#", /* K */
    "#..../#..../#..../#..../#..../#..../#####", /* L */
    "#...#/##.##/#.#.#/#.#.#/#...#/#...#/#...#", /* M */
    "#...#/##..#/#.#.#/#..##/#...#/#...#/#...#", /* N */
    ".###./#...#/#...#/#...#/#...#/#...#/.###.", /* O */
    "####./#...#/#...#/####./#..../#..../#....", /* P */
    ".###./#...#/#...#/#...#/#.#.#/#..#./.##.#", /* Q */
    "####./#...#/#...#/####./#.#../#..#./#...#", /* R */
    ".####/#..../#..../.###./....#/....#/####.", /* S */
    "#####/..#../..#../..#../..#../..#../..#..", /* T */
    "#...#/#...#/#...#/#...#/#...#/#...#/.###.", /* U */
    "#...#/#...#/#...#/#...#/#...#/.#.#./..#..", /* V */
    "#...#/#...#/#...#/#.#.#/#.#.#/##.##/#...#", /* W */
    "#...#/#...#/.#.#./..#../.#.#./#...#/#...#", /* X */
    "#...#/#...#/.#.#./..#../..#../..#../..#..", /* Y */
    "#####/....#/...#./..#../.#.../#..../#####", /* Z */
    ".###./.#.../.#.../.#.../.#.../.#.../.###.", /* [ */
    "#..../#..../.#.../..#../...#./....#/....#", /* \ */
    ".###./...#./...#./...#./...#./...#./.###.", /* ] */
    "..#../.#.#./#...#/...../...../...../.....", /* ^ */
    "...../...../...../...../...../...../#####", /* _ */
    ".#.../..#../...../...../...../...../.....", /* ` */
    "...../...../.###./....#/.####/#...#/.####", /* a */
    "#..../#..../####./#...#/#...#/#...#/####.", /* b */
    "...../...../.###./#..../#..../#..../.###.", /* c */
    "....#/....#/.####/#...#/#...#/#...#/.####", /* d */
    "...../...../.###./#...#/#####/#..../.###.", /* e */
    "..##./.#.../.#.../####./.#.../.#.../.#...", /* f */
    "...../.####/#...#/#...#/.####/....#/.###.", /* g */
    "#..../#..../####./#...#/#...#/#...#/#...#", /* h */
    "..#../...../.##../..#../..#../..#../.###.", /* i */
    "...#./...../..##./...#./...#./#..#./.##..", /* j */
    "#..../#..../#..#./#.#../##.../#.#../#..#.", /* k */
    ".##../..#../..#../..#../..#../..#../.###.", /* l */
    "...../...../##.#./#.#.#/#.#.#/#...#/#...#", /* m */
    "...../...../####./#...#/#...#/#...#/#...#", /* n */
    "...../...../.###./#...#/#...#/#...#/.###.", /* o */
    "...../...../####./#...#/####./#..../#....", /* p */
    "...../...../.####/#...#/.####/....#/....#", /* q */
    "...../...../#.##./##.../#..../#..../#....", /* r */
    "...../...../.####/#..../.###./....#/####.", /* s */
    ".#.../.#.../####./.#.../.#.../.#.../..##.", /* t */
    "...../...../#...#/#...#/#...#/#...#/.####", /* u */
    "...../...../#...#/#...#/#...#/.#.#./..#..", /* v */
    "...../...../#...#/#...#/#.#.#/#.#.#/.#.#.", /* w */
    "...../...../#...#/.#.#./..#../.#.#./#...#", /* x */
    "...../...../#...#/#...#/.####/....#/.###.", /* y */
    "...../...../#####/...#./..#../.#.../#####", /* z */
    "...#./..#../..#../.#.../..#../..#../...#.", /* { */
    "..#../..#../..#../..#../..#../..#../..#..", /* | */
    ".#.../..#../..#../...#./..#../..#../.#...", /* } */
    "...../...../.##.#/#.##./...../...../.....", /* ~ */
};

static u8 glifos[95][ALTURA_GLIFO][LARGURA_GLIFO];
static int iniciado;

static void desenhar_glifo_ponto(superficie_t *s, int x, int y, cor_t cor, int escala, u8 alfa);

void fonte_iniciar(void)
{
    for (int g = 0; g < 95; g++) {
        const char *arte_g = arte[g];
        int linha = 0;
        int coluna = 0;
        for (const char *p = arte_g; *p && linha < ALTURA_GLIFO; p++) {
            if (*p == '/') {
                linha++;
                coluna = 0;
                continue;
            }
            if (coluna < LARGURA_GLIFO)
                glifos[g][linha][coluna] = (*p == '#');
            coluna++;
        }
    }
    iniciado = 1;
}

static int indice_glifo(u32 codigo)
{
    if (codigo >= 32 && codigo <= 126)
        return (int)(codigo - 32);
    return -1;
}

static const composicao_t *achar_composicao(u32 codigo)
{
    for (tamanho_t i = 0; i < sizeof(composicoes) / sizeof(composicoes[0]); i++)
        if (composicoes[i].codigo == codigo)
            return &composicoes[i];
    return NULO;
}

int fonte_avancar(u32 codigo)
{
    (void)codigo;
    return AVANCO;
}

static void desenhar_glifo(superficie_t *s, int x, int y, int indice, cor_t cor, int escala, u8 alfa)
{
    for (int linha = 0; linha < ALTURA_GLIFO; linha++) {
        for (int coluna = 0; coluna < LARGURA_GLIFO; coluna++) {
            if (!glifos[indice][linha][coluna])
                continue;
            int px = x + coluna * escala;
            int py = y + linha * escala;
            if (escala == 1) {
                if (alfa >= 255)
                    desenhar_pixel(s, px, py, cor);
                else
                    desenhar_pixel_alfa(s, px, py, cor, alfa);
            } else {
                if (alfa >= 255)
                    desenhar_retangulo(s, px, py, escala, escala, cor);
                else
                    desenhar_retangulo_alfa(s, px, py, escala, escala, cor, alfa);
            }
        }
    }
}

static void desenhar_acento(superficie_t *s, int x, int y, u8 acento, cor_t cor, int escala, u8 alfa)
{
    switch (acento) {
    case ACENTO_AGUDO:
        desenhar_glifo_ponto(s, x + 3, y, cor, escala, alfa);
        break;
    case ACENTO_GRAVE:
        desenhar_glifo_ponto(s, x + 1, y, cor, escala, alfa);
        break;
    case ACENTO_CIRCUNFLEXO:
        desenhar_glifo_ponto(s, x + 1, y, cor, escala, alfa);
        desenhar_glifo_ponto(s, x + 2, y, cor, escala, alfa);
        desenhar_glifo_ponto(s, x + 3, y, cor, escala, alfa);
        break;
    case ACENTO_TILDE:
        desenhar_glifo_ponto(s, x + 1, y, cor, escala, alfa);
        desenhar_glifo_ponto(s, x + 3, y, cor, escala, alfa);
        break;
    case ACENTO_CEDILHA:
        desenhar_glifo_ponto(s, x + 2, y + 7, cor, escala, alfa);
        desenhar_glifo_ponto(s, x + 3, y + 7, cor, escala, alfa);
        break;
    }
}

static void desenhar_glifo_ponto(superficie_t *s, int x, int y, cor_t cor, int escala, u8 alfa)
{
    if (escala == 1) {
        if (alfa >= 255)
            desenhar_pixel(s, x, y, cor);
        else
            desenhar_pixel_alfa(s, x, y, cor, alfa);
    } else if (alfa >= 255) {
        desenhar_retangulo(s, x, y, escala, escala, cor);
    } else {
        desenhar_retangulo_alfa(s, x, y, escala, escala, cor, alfa);
    }
}

void fonte_desenhar_alfa(superficie_t *s, int x, int y, u32 codigo, cor_t cor, int escala, u8 alfa)
{
    if (!iniciado)
        fonte_iniciar();
    if (escala < 1)
        escala = 1;

    int indice = indice_glifo(codigo);
    if (indice >= 0) {
        desenhar_glifo(s, x, y, indice, cor, escala, alfa);
        return;
    }
    const composicao_t *comp = achar_composicao(codigo);
    if (!comp) {
        desenhar_glifo(s, x, y, '?' - 32, cor, escala, alfa);
        return;
    }
    int base = indice_glifo((u32)comp->base);
    if (comp->acento == ACENTO_CEDILHA) {
        desenhar_glifo(s, x, y, base, cor, escala, alfa);
    } else {
        desenhar_glifo(s, x, y + escala, base, cor, escala, alfa);
    }
    desenhar_acento(s, x, y, comp->acento, cor, escala, alfa);
}

void fonte_desenhar(superficie_t *s, int x, int y, u32 codigo, cor_t cor, int escala)
{
    fonte_desenhar_alfa(s, x, y, codigo, cor, escala, 255);
}
