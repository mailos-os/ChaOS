#include "temporizador.h"
#include "../lib/sys.h"
#include "../lib/texto.h"

u32 temporizador_milisegundos(void)
{
    return (u32)sys_chamar(SYS_TEMPO_MS, 0, 0, 0, 0, 0);
}

void temporizador_esperar(u32 ms)
{
    sys1(SYS_ESPERAR_MS, (u64)ms);
}

static syscall_sistema_info_t si(void){ syscall_sistema_info_t s; memoria_preencher(&s,0,sizeof(s)); sys1(SYS_SISTEMA_INFO,(u64)&s); return s; }
u64 temporizador_uptime_segundos(void){ return si().uptime_segundos; }
u64 temporizador_tiques(void){ return si().tiques; }
