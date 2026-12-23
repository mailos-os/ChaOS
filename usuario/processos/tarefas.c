#include "tarefas.h"
#include "../lib/sys.h"
#include "../lib/texto.h"
u32 tarefas_contador(void){ syscall_sistema_info_t s; memoria_preencher(&s,0,sizeof(s)); sys1(SYS_SISTEMA_INFO,(u64)&s); return s.tarefas_execucoes; }
