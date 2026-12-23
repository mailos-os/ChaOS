/* ==========================================================================
 * ChaOS / Mailos - Gerenciamento de processos (implementação)
 * ========================================================================== */
#include "processo.h"
#include "../memoria/monte.h"
#include "../lib/texto.h"
#include "../io.h"

#define MAX_PROCESSOS 8
#define TAMANHO_PILHA (16 * 1024)

struct processo {
    u64 rsp;
    u64 pid;
    char nome[32];
    u8 estado;
    u8 *pilha;
    funcao_processo_t funcao;
    void *dados;
    struct processo *proximo;
};

extern void trocar_contexto(u64 *rsp_antigo, u64 rsp_novo);
extern void trampolim_processo(void);

static processo_t processos[MAX_PROCESSOS];
static int quantidade;
static u64 proximo_pid = 1;
static processo_t *atual;

void processos_iniciar(void)
{
    quantidade = 1;
    proximo_pid = 1;
    atual = &processos[0];
    memoria_preencher(atual, 0, sizeof(*atual));
    atual->pid = proximo_pid++;
    texto_copiar(atual->nome, "nucleo");
    atual->estado = PROCESSO_EXECUTANDO;
    atual->proximo = atual;
}

processo_t *processo_criar(const char *nome, funcao_processo_t funcao, void *dados)
{
    if (quantidade >= MAX_PROCESSOS)
        return NULO;

    processo_t *p = &processos[quantidade];
    memoria_preencher(p, 0, sizeof(*p));
    p->pid = proximo_pid++;
    texto_copiar_n(p->nome, nome, sizeof(p->nome) - 1);
    p->funcao = funcao;
    p->dados = dados;
    p->estado = PROCESSO_PRONTO;
    p->pilha = alocar(TAMANHO_PILHA);
    if (!p->pilha)
        return NULO;

    /* monta a pilha inicial: o contexto "salvo" que trocar_contexto retoma */
    u64 *topo = (u64 *)(p->pilha + TAMANHO_PILHA);
    topo = (u64 *)((u64)topo & ~0xFULL);
    *--topo = (u64)trampolim_processo; /* endereço de retorno */
    *--topo = 0;                       /* rbp */
    *--topo = 0;                       /* rbx */
    *--topo = (u64)funcao;             /* r12 = função */
    *--topo = (u64)dados;              /* r13 = dados */
    *--topo = 0;                       /* r14 */
    *--topo = 0;                       /* r15 */
    p->rsp = (u64)topo;

    /* insere depois do processo atual */
    p->proximo = atual->proximo;
    atual->proximo = p;
    quantidade++;
    return p;
}

void escalonar(void)
{
    if (!atual || !atual->proximo || atual->proximo == atual)
        return;

    processo_t *anterior = atual;
    processo_t *proximo = anterior->proximo;
    while (proximo->estado == PROCESSO_ENCERRADO && proximo != anterior)
        proximo = proximo->proximo;
    if (proximo == anterior)
        return;

    atual = proximo;
    anterior->estado = PROCESSO_PRONTO;
    atual->estado = PROCESSO_EXECUTANDO;
    trocar_contexto(&anterior->rsp, atual->rsp);
}

processo_t *processo_atual(void)
{
    return atual;
}

void finalizar_processo_atual(void)
{
    processo_t *p = atual;
    p->estado = PROCESSO_ENCERRADO;

    processo_t *anterior = p;
    while (anterior->proximo != p)
        anterior = anterior->proximo;
    anterior->proximo = p->proximo;

    processo_t *proximo = p->proximo;
    if (proximo == p) {
        desabilitar_interrupcoes();
        for (;;)
            aguardar_interrupcao();
    }

    atual = proximo;
    proximo->estado = PROCESSO_EXECUTANDO;
    trocar_contexto(&p->rsp, proximo->rsp);
    for (;;)
        aguardar_interrupcao();
}

int processo_quantidade(void)
{
    if (!atual)
        return 0;
    int n = 0;
    processo_t *p = atual;
    do {
        n++;
        p = p->proximo;
    } while (p != atual);
    return n;
}

processo_t *processo_primeiro(void)
{
    return atual;
}

processo_t *processo_proximo(processo_t *p)
{
    return p ? p->proximo : NULO;
}

const char *processo_nome(processo_t *p)
{
    return p ? p->nome : "?";
}

u64 processo_pid(processo_t *p)
{
    return p ? p->pid : 0;
}

u8 processo_estado(processo_t *p)
{
    return p ? p->estado : PROCESSO_ENCERRADO;
}

const char *processo_estado_nome(u8 estado)
{
    switch (estado) {
    case PROCESSO_PRONTO: return "pronto";
    case PROCESSO_EXECUTANDO: return "executando";
    case PROCESSO_BLOQUEADO: return "bloqueado";
    default: return "encerrado";
    }
}
