#ifndef CHAOS_USER_PROCESSO_H
#define CHAOS_USER_PROCESSO_H

#include "../tipos.h"

typedef struct processo processo_t;

enum estado_processo {
    PROCESSO_PRONTO = 0,
    PROCESSO_EXECUTANDO,
    PROCESSO_BLOQUEADO,
    PROCESSO_ENCERRADO
};

int processo_quantidade(void);
processo_t *processo_primeiro(void);
processo_t *processo_proximo(processo_t *p);
const char *processo_nome(processo_t *p);
u64 processo_pid(processo_t *p);
u8 processo_estado(processo_t *p);
const char *processo_estado_nome(u8 estado);

#endif
