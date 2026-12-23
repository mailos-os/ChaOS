/* ==========================================================================
 * ChaOS / Mailos - Aplicativo Monitor do Sistema
 * ========================================================================== */
#include "../ui.h"
#include "../icone.h"
#include "../../memoria/fpm.h"
#include "../../memoria/monte.h"
#include "../../memoria/paginacao.h"
#include "../../arquitetura/temporizador.h"
#include "../../processos/processo.h"
#include "../../processos/tarefas.h"
#include "../../lib/formatar.h"

static void linha_info(superficie_t *s, tema_t *t, int x, int y, const char *rotulo,
                       const char *valor)
{
    desenhar_texto(s, x, y, rotulo, t->texto_suave, 1);
    desenhar_texto(s, x + 190, y, valor, t->texto, 1);
}

static void monitor_desenhar(janela_t *j, superficie_t *s, int x, int y, int largura, int altura)
{
    (void)j;
    tema_t *t = tema_atual();
    char valor[96];

    desenhar_texto(s, x + 24, y + 16, "Monitor do Sistema", t->texto, 2);

    int py = y + 44;
    widget_painel(s, x + 24, py, largura - 48, 92);
    desenhar_texto(s, x + 40, py + 12, "RAM", t->texto, 1);
    u64 total = fpm_paginas_totais();
    u64 livres = fpm_paginas_livres();
    int uso = total ? (int)((total - livres) * 100 / total) : 0;
    widget_barra_progresso(s, x + 40, py + 30, largura - 80, 12, uso);
    formatar(valor, sizeof(valor), "%lu MiB em uso de %lu MiB (%d%%)",
             (unsigned long)((total - livres) * 4 / 1024), (unsigned long)(total * 4 / 1024), uso);
    desenhar_texto(s, x + 40, py + 50, valor, t->texto_suave, 1);
    formatar(valor, sizeof(valor), "Páginas livres: %lu  |  Tabelas de página: %lu KiB",
             (unsigned long)livres, (unsigned long)(paginacao_espaco_usado() / 1024));
    desenhar_texto(s, x + 40, py + 66, valor, t->texto_suave, 1);

    py += 104;
    widget_painel(s, x + 24, py, largura - 48, 88);
    desenhar_texto(s, x + 40, py + 12, "Sistema", t->texto, 1);
    formatar(valor, sizeof(valor), "%lu segundos", (unsigned long)temporizador_uptime_segundos());
    linha_info(s, t, x + 40, py + 32, "Tempo ligado", valor);
    formatar(valor, sizeof(valor), "%lu KiB em uso de %lu KiB",
             (unsigned long)(monte_bytes_em_uso() / 1024), (unsigned long)(monte_bytes_totais() / 1024));
    linha_info(s, t, x + 40, py + 48, "Alocador do núcleo", valor);
    formatar(valor, sizeof(valor), "%lu tiques", (unsigned long)temporizador_tiques());
    linha_info(s, t, x + 40, py + 64, "Temporizador", valor);

    py += 100;
    widget_painel(s, x + 24, py, largura - 48, 130);
    desenhar_texto(s, x + 40, py + 12, "Processos", t->texto, 1);
    processo_t *p = processo_primeiro();
    int total_processos = processo_quantidade();
    for (int i = 0; i < total_processos && i < 4; i++) {
        formatar(valor, sizeof(valor), "#%lu  %s  -  %s", (unsigned long)processo_pid(p),
                 processo_nome(p), processo_estado_nome(processo_estado(p)));
        desenhar_texto(s, x + 40, py + 30 + i * 14, valor, t->texto_suave, 1);
        p = processo_proximo(p);
    }
    formatar(valor, sizeof(valor), "Janelas: %d  |  Tarefa contador: %lu execuções",
             janela_quantidade(), (unsigned long)tarefas_contador());
    desenhar_texto(s, x + 40, py + 92, valor, t->texto_suave, 1);
    formatar(valor, sizeof(valor), "Foco: %s",
             janela_focada() ? janela_focada()->titulo : "nenhuma janela");
    desenhar_texto(s, x + 40, py + 108, valor, t->texto_suave, 1);
    (void)altura;
}

const aplicativo_t app_monitor = {
    .id = "monitor",
    .nome = "Monitor do Sistema",
    .descricao = "Memória, tempo e janelas",
    .icone = ICONE_MONITOR,
    .largura_padrao = 640,
    .altura_padrao = 620,
    .desenhar = monitor_desenhar,
};
