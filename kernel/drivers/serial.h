/* ==========================================================================
 * ChaOS / Mailos - Porta serial (depuração)
 * ========================================================================== */
#ifndef CHAOS_SERIAL_H
#define CHAOS_SERIAL_H

#include "../tipos.h"

void serial_iniciar(void);
void serial_escrever_caractere(char c);
void serial_escrever(const char *texto);
void serial_printf(const char *formato, ...);

#endif
