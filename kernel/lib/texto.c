/* ==========================================================================
 * ChaOS / Mailos - Biblioteca de texto e memória (implementação)
 * ========================================================================== */
#include "texto.h"

tamanho_t texto_tamanho(const char *texto)
{
    tamanho_t n = 0;
    while (texto[n])
        n++;
    return n;
}

int texto_comparar(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return (u8)*a - (u8)*b;
}

int texto_comparar_n(const char *a, const char *b, tamanho_t n)
{
    while (n && *a && *a == *b) {
        a++;
        b++;
        n--;
    }
    if (!n)
        return 0;
    return (u8)*a - (u8)*b;
}

char *texto_copiar(char *destino, const char *origem)
{
    char *inicio = destino;
    while ((*destino++ = *origem++))
        ;
    return inicio;
}

char *texto_copiar_n(char *destino, const char *origem, tamanho_t n)
{
    tamanho_t i = 0;
    for (; i + 1 < n && origem[i]; i++)
        destino[i] = origem[i];
    if (n)
        destino[i] = 0;
    return destino;
}

char *texto_concatenar(char *destino, const char *origem)
{
    char *fim = destino + texto_tamanho(destino);
    texto_copiar(fim, origem);
    return destino;
}

char *texto_procurar(const char *texto, char caractere)
{
    while (*texto && *texto != caractere)
        texto++;
    return *texto == caractere ? (char *)texto : NULO;
}

char *texto_procurar_sub(const char *texto, const char *sub)
{
    if (!*sub)
        return (char *)texto;
    for (; *texto; texto++) {
        const char *a = texto;
        const char *b = sub;
        while (*a && *b && *a == *b) {
            a++;
            b++;
        }
        if (!*b)
            return (char *)texto;
    }
    return NULO;
}

char *texto_ultima_barra(const char *caminho)
{
    const char *ultima = NULO;
    while (*caminho) {
        if (*caminho == '/')
            ultima = caminho;
        caminho++;
    }
    return (char *)ultima;
}

void *memoria_copiar(void *destino, const void *origem, tamanho_t n)
{
    u8 *d = destino;
    const u8 *o = origem;
    for (tamanho_t i = 0; i < n; i++)
        d[i] = o[i];
    return destino;
}

void *memoria_mover(void *destino, const void *origem, tamanho_t n)
{
    u8 *d = destino;
    const u8 *o = origem;
    if (d < o) {
        for (tamanho_t i = 0; i < n; i++)
            d[i] = o[i];
    } else if (d > o) {
        for (tamanho_t i = n; i > 0; i--)
            d[i - 1] = o[i - 1];
    }
    return destino;
}

void *memoria_preencher(void *destino, int valor, tamanho_t n)
{
    u8 *d = destino;
    for (tamanho_t i = 0; i < n; i++)
        d[i] = (u8)valor;
    return destino;
}

int utf8_decodificar(const char *texto, u32 *ponto)
{
    const u8 *t = (const u8 *)texto;
    if (t[0] < 0x80) {
        *ponto = t[0];
        return 1;
    }
    if ((t[0] & 0xE0) == 0xC0) {
        *ponto = ((u32)(t[0] & 0x1F) << 6) | (t[1] & 0x3F);
        return 2;
    }
    if ((t[0] & 0xF0) == 0xE0) {
        *ponto = ((u32)(t[0] & 0x0F) << 12) | ((u32)(t[1] & 0x3F) << 6) | (t[2] & 0x3F);
        return 3;
    }
    if ((t[0] & 0xF8) == 0xF0) {
        *ponto = ((u32)(t[0] & 0x07) << 18) | ((u32)(t[1] & 0x3F) << 12) |
                 ((u32)(t[2] & 0x3F) << 6) | (t[3] & 0x3F);
        return 4;
    }
    *ponto = '?';
    return 1;
}
