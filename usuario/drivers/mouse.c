#include "mouse.h"
#include "../lib/sys.h"

void mouse_iniciar(void) { /* núcleo já inicializou */ }
void mouse_definir_limites(int largura, int altura) { (void)largura; (void)altura; }

void mouse_definir_sensibilidade(int valor)
{
    sys1(SYS_MOUSE_DEFINIR_SENSIBILIDADE, (u64)(int)valor);
}

int mouse_sensibilidade(void)
{
    return (int)sys_chamar(SYS_MOUSE_SENSIBILIDADE, 0, 0, 0, 0, 0);
}

estado_mouse_t mouse_estado(void)
{
    estado_mouse_t e = {0, 0, 0};
    sys1(SYS_MOUSE_ESTADO, (u64)&e);
    return e;
}

int mouse_ler_evento(evento_mouse_t *evento)
{
    return (int)sys1(SYS_MOUSE_LER, (u64)evento);
}
