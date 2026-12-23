/* ==========================================================================
 * ChaOS / Mailos - Chamadas de sistema
 * --------------------------------------------------------------------------
 * Interface única entre os aplicativos e o núcleo. Por enquanto os
 * aplicativos rodam no anel 0, mas a interface (INT 0x80) já é a mesma que
 * será usada pelo espaço de usuário nas próximas versões.
 * ========================================================================== */
#include "tipos.h"
#include "arquitetura/idt.h"

void syscall_tratar(registradores_t *r)
{
    (void)r; /* tabela de chamadas implementada na próxima etapa */
}
