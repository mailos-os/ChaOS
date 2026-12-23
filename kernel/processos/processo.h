/* ==========================================================================
 * ChaOS / Mailos - Gerenciamento de processos
 * --------------------------------------------------------------------------
 * Primeira versão: tarefas do núcleo (processos leves) com escalonamento
 * cooperativo e troca de contexto em assembly. A estrutura do PCB já
 * reserva espaço para espaço de usuário, prioridades e preempção.
 * ========================================================================== */
#ifndef CHAOS_PROCESSO_H
#define CHAOS_PROCESSO_H

#include "../tipos.h"

typedef struct processo processo_t;
typedef void (*funcao_processo_t)(void *dados);

enum estado_processo {
    PROCESSO_PRONTO = 0,
    PROCESSO_EXECUTANDO,
    PROCESSO_BLOQUEADO,
    PROCESSO_ENCERRADO
};

void processos_iniciar(void);
processo_t *processo_criar(const char *nome, funcao_processo_t funcao, void *dados);
void escalonar(void);
processo_t *processo_atual(void);
void finalizar_processo_atual(void);

int processo_quantidade(void);
processo_t *processo_primeiro(void);
processo_t *processo_proximo(processo_t *p);
const char *processo_nome(processo_t *p);
u64 processo_pid(processo_t *p);
u8 processo_estado(processo_t *p);
const char *processo_estado_nome(u8 estado);

#endif
