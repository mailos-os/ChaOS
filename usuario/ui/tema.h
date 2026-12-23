/* ==========================================================================
 * ChaOS / Mailos - Sistema de temas
 * --------------------------------------------------------------------------
 * As cores e métricas padrão vêm de configuracao/identidade.json (gerado em
 * tema_gerado.h). Temas alternativos são definidos aqui e podem ser trocados
 * em tempo de execução pelas Configurações.
 * ========================================================================== */
#ifndef CHAOS_TEMA_H
#define CHAOS_TEMA_H

#include "../tipos.h"
#include "grafico.h"

typedef struct {
    const char *nome;
    cor_t fundo;
    cor_t fundo_secundario;
    cor_t superficie;
    cor_t superficie_alta;
    cor_t borda;
    cor_t texto;
    cor_t texto_suave;
    cor_t destaque;
    cor_t destaque_secundario;
    cor_t sucesso;
    cor_t aviso;
    cor_t perigo;
    cor_t barra_tarefas;

    cor_t parede_topo;
    cor_t parede_base;
    cor_t parede_brilho;

    int raio_janela;
    int raio_botao;
    int raio_painel;
    int altura_barra;
    int espaco;
    int margem;
    int escala_fonte;
} tema_t;

void tema_iniciar(void);
tema_t *tema_atual(void);
int tema_quantidade(void);
const char *tema_nome(int indice);
tema_t *tema_por_indice(int indice);
void tema_definir(int indice);

#endif
