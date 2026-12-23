#include "teclado.h"
#include "../lib/sys.h"

int teclado_ler_evento(evento_tecla_t *evento)
{
    return (int)sys1(SYS_TECLADO_LER, (u64)evento);
}
