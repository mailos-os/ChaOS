#include "monte.h"
#include "../lib/sys.h"
#include "../lib/texto.h"

void *alocar(tamanho_t tamanho)
{
    return (void *)sys1(SYS_ALOCAR, (u64)tamanho);
}

void *alocar_zero(tamanho_t bytes)
{
    void *p = alocar(bytes);
    if (p)
        memoria_preencher(p, 0, bytes);
    return p;
}

void liberar(void *ptr)
{
    sys1(SYS_LIBERAR, (u64)ptr);
}

static syscall_sistema_info_t info_cache(void)
{
    syscall_sistema_info_t si;
    memoria_preencher(&si, 0, sizeof(si));
    sys1(SYS_SISTEMA_INFO, (u64)&si);
    return si;
}

u64 monte_bytes_em_uso(void) { return info_cache().monte_usado; }
u64 monte_bytes_totais(void) { return info_cache().monte_total; }
