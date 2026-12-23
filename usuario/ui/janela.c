/* ==========================================================================
 * ChaOS / Mailos - Gerenciador de janelas
 * --------------------------------------------------------------------------
 * Mantém a lista de janelas, a ordem de empilhamento (z), o foco e o
 * desenho das molduras. Cada aplicativo desenha apenas o seu conteúdo.
 * ========================================================================== */
#include "ui.h"
#include "icone.h"
#include "../lib/texto.h"
#include "../memoria/monte.h"
#include "../drivers/video.h"
#include "../drivers/mouse.h"

static janela_t lista[MAX_JANELAS];
static int quantidade;
static int proximo_id;
static int proximo_z;
static janela_t *focada;

void janela_iniciar(void)
{
    memoria_preencher(lista, 0, sizeof(lista));
    quantidade = 0;
    proximo_id = 1;
    proximo_z = 1;
    focada = NULO;
}

janela_t *janelas(void)
{
    return lista;
}

int janela_quantidade(void)
{
    return quantidade;
}

janela_t *janela_criar(const aplicativo_t *app)
{
    return janela_criar_com_argumento(app, "");
}

janela_t *janela_criar_com_argumento(const aplicativo_t *app, const char *argumento)
{
    if (quantidade >= MAX_JANELAS)
        return NULO;

    janela_t *j = &lista[quantidade];
    memoria_preencher(j, 0, sizeof(*j));
    j->id = proximo_id++;
    j->app = app;
    texto_copiar_n(j->titulo, app->nome, TITULO_MAX - 1);
    if (argumento)
        texto_copiar_n(j->argumento, argumento, sizeof(j->argumento) - 1);

    tema_t *t = tema_atual();
    j->largura = MIN(app->largura_padrao, (int)video_largura() - 80);
    j->altura = MIN(app->altura_padrao, (int)video_altura() - t->altura_barra - 80);
    j->x = (int)(video_largura() / 2 - (u32)j->largura / 2) + (quantidade % 3) * 24 - 24;
    /* centraliza na área livre abaixo da barra do topo */
    j->y = t->altura_barra +
           (int)((video_altura() - (u32)t->altura_barra) / 2 - (u32)j->altura / 2) -
           24 + (quantidade % 3) * 20;
    if (j->x < 10)
        j->x = 10;
    if (j->y < t->altura_barra + 10)
        j->y = t->altura_barra + 10;
    j->visivel = 1;
    j->z = proximo_z++;

    quantidade++;
    if (app->iniciar)
        app->iniciar(j);
    janela_focar(j);
    return j;
}

void janela_fechar(janela_t *j)
{
    if (!j || quantidade == 0)
        return;
    if (j->app->encerrar)
        j->app->encerrar(j);

    int indice = (int)(j - lista);
    for (int i = indice; i < quantidade - 1; i++)
        lista[i] = lista[i + 1];
    quantidade--;

    if (focada == j) {
        focada = NULO;
        /* foca a janela visível mais alta */
        for (int i = 0; i < quantidade; i++) {
            if (!lista[i].minimizada && (!focada || lista[i].z > focada->z))
                focada = &lista[i];
        }
    }
    ui_marcar_redesenho();
}

void janela_focar(janela_t *j)
{
    if (!j)
        return;
    j->minimizada = 0;
    j->z = proximo_z++;
    focada = j;
    ui_marcar_redesenho();
}

janela_t *janela_focada(void)
{
    return focada;
}

janela_t *janela_no_ponto(int x, int y)
{
    janela_t *melhor = NULO;
    for (int i = 0; i < quantidade; i++) {
        janela_t *j = &lista[i];
        if (!j->visivel || j->minimizada)
            continue;
        if (x >= j->x && x < j->x + j->largura && y >= j->y && y < j->y + j->altura) {
            if (!melhor || j->z > melhor->z)
                melhor = j;
        }
    }
    return melhor;
}

/* Geometria compartilhada entre desenho e teste de clique */

int janela_barra_titulo_em(janela_t *j, int x, int y)
{
    if (!j)
        return 0;
    return x >= j->x && x < j->x + j->largura && y >= j->y && y < j->y + JANELA_ALTURA_TITULO;
}

int janela_botao_em(janela_t *j, int x, int y)
{
    if (!j)
        return 0;
    int bx = j->x + j->largura - 24;
    int by = j->y + 9;
    if (y < by || y > by + JANELA_LARGURA_BOTAO)
        return 0;
    if (x >= bx && x < bx + JANELA_LARGURA_BOTAO)
        return 1; /* fechar */
    if (x >= bx - 22 && x < bx - 22 + JANELA_LARGURA_BOTAO)
        return 2; /* maximizar */
    if (x >= bx - 44 && x < bx - 44 + JANELA_LARGURA_BOTAO)
        return 3; /* minimizar */
    return 0;
}

void janela_enviar_evento(janela_t *j, evento_ui_t *e)
{
    if (j && j->app->evento)
        j->app->evento(j, e);
}

static void desenhar_moldura(superficie_t *s, janela_t *j, int ativa)
{
    tema_t *t = tema_atual();

    desenhar_sombra(s, j->x, j->y, j->largura, j->altura, t->raio_janela);
    desenhar_retangulo_arredondado(s, j->x, j->y, j->largura, j->altura, t->raio_janela,
                                  t->superficie);
    desenhar_contorno_arredondado(s, j->x, j->y, j->largura, j->altura, t->raio_janela,
                                 ativa ? t->destaque : t->borda);

    /* barra de título */
    desenhar_retangulo_arredondado(s, j->x + 1, j->y + 1, j->largura - 2, JANELA_ALTURA_TITULO - 1,
                                  t->raio_janela, t->superficie_alta);
    desenhar_retangulo(s, j->x + 1, j->y + JANELA_ALTURA_TITULO / 2, j->largura - 2, JANELA_ALTURA_TITULO / 2,
                       t->superficie_alta);

    desenhar_texto(s, j->x + 12, j->y + 11, j->titulo, t->texto, 1);

    /* botões da janela: fechar, maximizar, minimizar */
    int bx = j->x + j->largura - 24;
    int by = j->y + 9;
    estado_mouse_t m = mouse_estado();
    int hover_btn = 0;
    if (m.y >= by - 2 && m.y <= by + JANELA_LARGURA_BOTAO + 2) {
        if (m.x >= bx - 2 && m.x < bx + JANELA_LARGURA_BOTAO + 2) hover_btn = 1;
        else if (m.x >= bx - 24 && m.x < bx - 22 + JANELA_LARGURA_BOTAO + 2) hover_btn = 2;
        else if (m.x >= bx - 46 && m.x < bx - 44 + JANELA_LARGURA_BOTAO + 2) hover_btn = 3;
    }
    if (hover_btn == 1)
        desenhar_retangulo_arredondado_alfa(s, bx - 3, by - 3, JANELA_LARGURA_BOTAO + 6, JANELA_LARGURA_BOTAO + 6, 4, t->perigo, 40);
    if (hover_btn == 2)
        desenhar_retangulo_arredondado_alfa(s, bx - 25, by - 3, JANELA_LARGURA_BOTAO + 6, JANELA_LARGURA_BOTAO + 6, 4, t->destaque, 35);
    if (hover_btn == 3)
        desenhar_retangulo_arredondado_alfa(s, bx - 47, by - 3, JANELA_LARGURA_BOTAO + 6, JANELA_LARGURA_BOTAO + 6, 4, t->destaque, 35);
    desenhar_icone(s, bx, by, JANELA_LARGURA_BOTAO, ICONE_FECHAR, t->perigo);
    desenhar_icone(s, bx - 22, by, JANELA_LARGURA_BOTAO, ICONE_MAXIMIZAR, t->texto_suave);
    desenhar_icone(s, bx - 44, by, JANELA_LARGURA_BOTAO, ICONE_MINIMIZAR, t->texto_suave);

    /* área de conteúdo (recuada para respeitar os cantos arredondados) */
    int cx = j->x + JANELA_MARGEM_CONTEUDO;
    int cy = j->y + JANELA_ALTURA_TITULO;
    int cl = j->largura - 2 * JANELA_MARGEM_CONTEUDO;
    int ca = j->altura - JANELA_ALTURA_TITULO - JANELA_MARGEM_CONTEUDO;
    definir_recorte(s, cx, cy, cl, ca);
    if (j->app->desenhar)
        j->app->desenhar(j, s, cx, cy, cl, ca);
    limpar_recorte(s);
}

void janela_desenhar_todas(superficie_t *s)
{
    int ordem[MAX_JANELAS];
    int n = 0;
    for (int i = 0; i < quantidade; i++)
        if (lista[i].visivel && !lista[i].minimizada)
            ordem[n++] = i;

    /* ordenação por z crescente (inserção - poucas janelas) */
    for (int i = 1; i < n; i++) {
        int chave = ordem[i];
        int k = i - 1;
        while (k >= 0 && lista[ordem[k]].z > lista[chave].z) {
            ordem[k + 1] = ordem[k];
            k--;
        }
        ordem[k + 1] = chave;
    }

    for (int i = 0; i < n; i++)
        desenhar_moldura(s, &lista[ordem[i]], &lista[ordem[i]] == focada);
}
