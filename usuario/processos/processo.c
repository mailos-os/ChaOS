#include "processo.h"
#include "../lib/sys.h"
#include "../lib/texto.h"

static syscall_proc_info_t cache[16];
static int cache_n = 0;

static void atualizar(void)
{
    /* conta via sistema_info */
    syscall_sistema_info_t si;
    memoria_preencher(&si, 0, sizeof(si));
    sys1(SYS_SISTEMA_INFO, (u64)&si);
    cache_n = (int)si.processos;
    if (cache_n > 16) cache_n = 16;
    for (int i = 0; i < cache_n; i++) {
        memoria_preencher(&cache[i], 0, sizeof(cache[i]));
        sys2(SYS_PROC_INFO, (u64)i, (u64)&cache[i]);
    }
}

int processo_quantidade(void)
{
    syscall_sistema_info_t si;
    memoria_preencher(&si, 0, sizeof(si));
    sys1(SYS_SISTEMA_INFO, (u64)&si);
    return (int)si.processos;
}

processo_t *processo_primeiro(void)
{
    atualizar();
    if (cache_n <= 0) return 0;
    return (processo_t *)(long)1;
}

processo_t *processo_proximo(processo_t *p)
{
    int idx = (int)(long)p - 1;
    idx++;
    if (idx < 0 || idx >= cache_n) return processo_primeiro();
    return (processo_t *)(long)(idx + 1);
}

const char *processo_nome(processo_t *p)
{
    int idx = (int)(long)p - 1;
    if (idx < 0 || idx >= cache_n) return "?";
    return cache[idx].nome;
}

u64 processo_pid(processo_t *p)
{
    int idx = (int)(long)p - 1;
    if (idx < 0 || idx >= cache_n) return 0;
    return cache[idx].pid;
}

u8 processo_estado(processo_t *p)
{
    int idx = (int)(long)p - 1;
    if (idx < 0 || idx >= cache_n) return PROCESSO_ENCERRADO;
    return cache[idx].estado;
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
