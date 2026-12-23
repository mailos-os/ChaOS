/* ==========================================================================
 * ChaOS / Mailos - Chamadas de sistema (núcleo)
 * ========================================================================== */
#ifndef CHAOS_SYSCALL_H
#define CHAOS_SYSCALL_H

#include "tipos.h"
#include "arquitetura/idt.h"
#include "compartilhado/syscalls.h"

void syscall_tratar(registradores_t *r);

#endif
