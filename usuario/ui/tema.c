/* ==========================================================================
 * ChaOS / Mailos - Sistema de temas (implementação)
 * ========================================================================== */
#include "tema.h"
#include "tema_gerado.h"

static const tema_t temas[] = {
    {
        .nome = "Floresta",
        .fundo = COR_RGB(6, 20, 16),
        .fundo_secundario = COR_RGB(10, 32, 26),
        .superficie = COR_RGB(14, 40, 32),
        .superficie_alta = COR_RGB(20, 52, 42),
        .borda = COR_RGB(38, 78, 62),
        .texto = COR_RGB(230, 250, 240),
        .texto_suave = COR_RGB(140, 180, 160),
        .destaque = COR_RGB(80, 220, 160),
        .destaque_secundario = COR_RGB(230, 220, 100),
        .sucesso = COR_RGB(90, 230, 140),
        .aviso = COR_RGB(240, 200, 90),
        .perigo = COR_RGB(240, 110, 110),
        .barra_tarefas = COR_RGB(8, 24, 20),
        .parede_topo = COR_RGB(8, 30, 24),
        .parede_base = COR_RGB(20, 48, 34),
        .parede_brilho = COR_RGB(40, 110, 80),
        .raio_janela = 12,
        .raio_botao = 8,
        .raio_painel = 16,
        .altura_barra = 44,
        .espaco = 8,
        .margem = 12,
        .escala_fonte = 1,
    },
};

static int indice_atual;

void tema_iniciar(void)
{
    indice_atual = 0;
}

tema_t *tema_atual(void)
{
    return (tema_t *)&temas[indice_atual];
}

int tema_quantidade(void)
{
    return (int)(sizeof(temas) / sizeof(temas[0]));
}

const char *tema_nome(int indice)
{
    if (indice < 0 || indice >= tema_quantidade())
        return "?";
    return temas[indice].nome;
}

tema_t *tema_por_indice(int indice)
{
    if (indice < 0 || indice >= tema_quantidade())
        return NULO;
    return (tema_t *)&temas[indice];
}

void tema_definir(int indice)
{
    if (indice >= 0 && indice < tema_quantidade())
        indice_atual = indice;
}
