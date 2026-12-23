#include "fpm.h"
#include "../lib/sys.h"
#include "../lib/texto.h"
static syscall_sistema_info_t si(void){ syscall_sistema_info_t s; memoria_preencher(&s,0,sizeof(s)); sys1(SYS_SISTEMA_INFO,(u64)&s); return s; }
u64 fpm_paginas_totais(void){ return si().paginas_totais; }
u64 fpm_paginas_livres(void){ return si().paginas_livres; }
