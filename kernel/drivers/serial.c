/* ==========================================================================
 * ChaOS / Mailos - Porta serial COM1 (depuração e diagnóstico)
 * ========================================================================== */
#include "serial.h"
#include "../io.h"
#include "../lib/formatar.h"

#define PORTA_SERIAL 0x3F8

void serial_iniciar(void)
{
    saida_porta8(PORTA_SERIAL + 1, 0x00); /* sem interrupções */
    saida_porta8(PORTA_SERIAL + 3, 0x80); /* habilita DLAB */
    saida_porta8(PORTA_SERIAL + 0, 0x01); /* divisor = 1 (115200 bps) */
    saida_porta8(PORTA_SERIAL + 1, 0x00);
    saida_porta8(PORTA_SERIAL + 3, 0x03); /* 8 bits, sem paridade, 1 stop */
    saida_porta8(PORTA_SERIAL + 2, 0xC7); /* FIFO */
    saida_porta8(PORTA_SERIAL + 4, 0x0B); /* modem control */
}

void serial_escrever_caractere(char c)
{
    while (!(entrada_porta8(PORTA_SERIAL + 5) & 0x20))
        ;
    saida_porta8(PORTA_SERIAL, (u8)c);
}

void serial_escrever(const char *texto)
{
    while (*texto)
        serial_escrever_caractere(*texto++);
}

void serial_printf(const char *formato, ...)
{
    char buffer[512];
    __builtin_va_list args;
    __builtin_va_start(args, formato);
    formatar_lista(buffer, sizeof(buffer), formato, args);
    __builtin_va_end(args);
    serial_escrever(buffer);
}
