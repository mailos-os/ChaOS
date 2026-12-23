/* ==========================================================================
 * ChaOS / Mailos - Aplicativo Configurações
 * ========================================================================== */
#include "../ui.h"
#include "../icone.h"
#include "../../drivers/mouse.h"
#include "../../drivers/video.h"
#include "../../memoria/fpm.h"
#include "../../memoria/monte.h"
#include "../../lib/formatar.h"
#include "../../versao.h"

typedef struct {
    int aba;
} estado_configuracoes_t;

#define LARGURA_LATERAL 150
#define ALTURA_ABA 34

static const char *const nomes_abas[] = {"Tela", "Mouse", "Sistema"};
#define TOTAL_ABAS 3

static void configuracoes_iniciar(janela_t *j)
{
    j->estado = alocar_zero(sizeof(estado_configuracoes_t));
}


static void desenhar_aba_video(superficie_t *s, tema_t *t, int x, int y, int largura)
{
    desenhar_texto(s, x, y, "Tela", t->texto, 2);

    char valor[96];
    formatar(valor, sizeof(valor), "Resolução atual: %ux%u a 32 bits", video_largura(), video_altura());
    desenhar_texto(s, x, y + 24, valor, t->texto_suave, 1);

    desenhar_texto(s, x, y + 74, "Brilho da tela", t->texto, 1);
    widget_botao(s, x, y + 90, 30, 28, "-", 0, 0);
    widget_botao(s, x + 84, y + 90, 30, 28, "+", 0, 0);
    char valor_brilho[16];
    formatar(valor_brilho, sizeof(valor_brilho), "%d%%", ui_brilho());
    desenhar_texto(s, x + 44, y + 100, valor_brilho, t->texto, 1);
    widget_barra_progresso(s, x + 130, y + 99, largura - 170, 10, ui_brilho());
}

static void desenhar_aba_mouse(superficie_t *s, tema_t *t, int x, int y, int largura)
{
    desenhar_texto(s, x, y, "Mouse", t->texto, 2);
    desenhar_texto(s, x, y + 24, "Velocidade do ponteiro", t->texto, 1);

    widget_botao(s, x, y + 44, 30, 28, "-", 0, 0);
    widget_botao(s, x + 84, y + 44, 30, 28, "+", 0, 0);
    char valor[32];
    formatar(valor, sizeof(valor), "%dx", mouse_sensibilidade());
    desenhar_texto(s, x + 44, y + 54, valor, t->texto, 1);
    widget_barra_progresso(s, x + 130, y + 53, largura - 170, 10,
                           mouse_sensibilidade() * 100 / 4);
}

static void desenhar_aba_sistema(superficie_t *s, tema_t *t, int x, int y, int largura)
{
    char valor[128];

    desenhar_texto(s, x, y, "Sistema", t->texto, 2);
    desenhar_texto(s, x, y + 30, "Codinome: " CHAOS_CODINOME, t->texto, 1);
    desenhar_texto(s, x, y + 50, CHAOS_VERSAO_COMPLETA, t->texto_suave, 1);

    /* identidade do sistema */
    widget_painel(s, x, y + 78, largura, 104);
    desenhar_texto(s, x + 16, y + 94, "Arquitetura: x86_64", t->texto, 1);
    desenhar_texto(s, x + 16, y + 118, "Sistema de arquivos: MAFS (100% em RAM, sem disco)",
                   t->texto, 1);
    formatar(valor, sizeof(valor), "Memória utilizada: %lu MiB de %lu MiB",
             (unsigned long)((fpm_paginas_totais() - fpm_paginas_livres()) * 4 / 1024),
             (unsigned long)(fpm_paginas_totais() * 4 / 1024));
    desenhar_texto(s, x + 16, y + 142, valor, t->texto, 1);

    widget_botao(s, x, y + 202, 110, 30, "Reiniciar", 0, 0);
    widget_botao(s, x + 120, y + 202, 110, 30, "Desligar", 0, 0);
}

static void configuracoes_desenhar(janela_t *j, superficie_t *s, int x, int y, int largura, int altura)
{
    estado_configuracoes_t *e = j->estado;
    tema_t *t = tema_atual();

    desenhar_retangulo(s, x, y, largura, altura, t->fundo_secundario);
    desenhar_retangulo(s, x, y, LARGURA_LATERAL, altura, t->fundo);
    desenhar_retangulo(s, x + LARGURA_LATERAL, y, 1, altura, t->borda);

    desenhar_icone(s, x + 16, y + 16, 22, ICONE_CONFIGURACOES, t->destaque);
    desenhar_texto(s, x + 46, y + 23, "Configurações", t->texto, 1);

    for (int i = 0; i < TOTAL_ABAS; i++) {
        int by = y + 56 + i * (ALTURA_ABA + 6);
        int ativa = i == e->aba;
        if (ativa)
            desenhar_retangulo_arredondado(s, x + 8, by, LARGURA_LATERAL - 16, ALTURA_ABA, 8,
                                          t->superficie_alta);
        desenhar_texto(s, x + 20, by + (ALTURA_ABA - 8) / 2, nomes_abas[i], ativa ? t->texto : t->texto_suave, 1);
    }

    int cx = x + LARGURA_LATERAL + 24;
    int cy = y + 22;
    int cl = largura - LARGURA_LATERAL - 48;
    switch (e->aba) {
    case 0: desenhar_aba_video(s, t, cx, cy, cl); break;
    case 1: desenhar_aba_mouse(s, t, cx, cy, cl); break;
    case 2: desenhar_aba_sistema(s, t, cx, cy, cl); break;
    }
}

static void configuracoes_evento(janela_t *j, evento_ui_t *ev)
{
    estado_configuracoes_t *e = j->estado;
    if (ev->tipo != EVENTO_MOUSE_BOTAO || !ev->pressionado)
        return;

    int x = ev->x, y = ev->y;

    for (int i = 0; i < TOTAL_ABAS; i++) {
        int by = 56 + i * (ALTURA_ABA + 6);
        if (x >= 8 && x < LARGURA_LATERAL - 8 && y >= by && y < by + ALTURA_ABA) {
            e->aba = i;
            ui_marcar_redesenho();
            return;
        }
    }

    int cx = LARGURA_LATERAL + 24;
    int cy = 22;

    switch (e->aba) {
    case 0: /* Tela: brilho */
        if (y >= cy + 90 && y < cy + 118) {
            if (x >= cx && x < cx + 30)
                ui_definir_brilho(ui_brilho() - 10);
            else if (x >= cx + 84 && x < cx + 114)
                ui_definir_brilho(ui_brilho() + 10);
        }
        break;
    case 1: /* Mouse: sensibilidade */
        if (y >= cy + 44 && y < cy + 72) {
            if (x >= cx && x < cx + 30)
                mouse_definir_sensibilidade(mouse_sensibilidade() - 1);
            else if (x >= cx + 84 && x < cx + 114)
                mouse_definir_sensibilidade(mouse_sensibilidade() + 1);
        }
        break;
    case 2: /* Sistema */
        if (y >= cy + 202 && y < cy + 232) {
            if (x >= cx && x < cx + 110)
                ui_reiniciar();
            else if (x >= cx + 120 && x < cx + 230)
                ui_desligar();
        }
        break;
    }
    ui_marcar_redesenho();
}

const aplicativo_t app_configuracoes = {
    .id = "configuracoes",
    .nome = "Configurações",
    .descricao = "Tela, mouse e sistema",
    .icone = ICONE_CONFIGURACOES,
    .largura_padrao = 700,
    .altura_padrao = 460,
    .iniciar = configuracoes_iniciar,
    .desenhar = configuracoes_desenhar,
    .evento = configuracoes_evento,
};
