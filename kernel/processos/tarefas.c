/* ==========================================================================
 * ChaOS / Mailos - Tarefas de segundo plano
 * --------------------------------------------------------------------------
 * Demonstra o escalonador: uma tarefa do núcleo que trabalha em pequenas
 * fatias e devolve o controle de forma cooperativa.
 * ========================================================================== */
#include "tarefas.h"
#include "processo.h"

static volatile u64 contador;

static void tarefa_contador(void *dados)
{
    (void)dados;
    for (;;) {
        contador++;
        escalonar();
    }
}

void tarefas_iniciar(void)
{
    processo_criar("contador", tarefa_contador, NULO);
}

u64 tarefas_contador(void)
{
    return contador;
}
