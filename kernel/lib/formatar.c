/* ==========================================================================
 * ChaOS / Mailos - Formatação de texto (implementação própria)
 * ========================================================================== */
#include "formatar.h"

typedef struct {
    char *destino;
    tamanho_t limite;
    tamanho_t escritos;
} escritor_t;

static void escrever(escritor_t *e, char c)
{
    if (e->escritos + 1 < e->limite)
        e->destino[e->escritos] = c;
    e->escritos++;
}

static void escrever_cadeia(escritor_t *e, const char *texto)
{
    while (*texto)
        escrever(e, *texto++);
}

static void escrever_inteiro(escritor_t *e, u64 valor, int base, int largura_minima, char preenchimento)
{
    char temporario[24];
    int i = 0;
    const char *digitos = "0123456789abcdef";

    if (!valor)
        temporario[i++] = '0';
    while (valor) {
        temporario[i++] = digitos[valor % (u64)base];
        valor /= (u64)base;
    }
    while (i < largura_minima) {
        temporario[i++] = preenchimento;
    }
    while (i)
        escrever(e, temporario[--i]);
}

int formatar_lista(char *saida, tamanho_t max, const char *formato, __builtin_va_list args)
{
    escritor_t e = {saida, max ? max : 1, 0};
    int longo = 0;

    while (*formato) {
        if (*formato != '%') {
            escrever(&e, *formato++);
            continue;
        }
        formato++;
        longo = 0;
        int largura = 0;
        char preenchimento = ' ';
        if (*formato == '0') {
            preenchimento = '0';
            formato++;
        }
        while (*formato >= '0' && *formato <= '9') {
            largura = largura * 10 + (*formato - '0');
            formato++;
        }
        if (*formato == 'l') {
            longo = 1;
            formato++;
        }
        switch (*formato) {
        case 's': {
            const char *s = __builtin_va_arg(args, const char *);
            if (!s)
                s = "(nulo)";
            escrever_cadeia(&e, s);
            break;
        }
        case 'c':
            escrever(&e, (char)__builtin_va_arg(args, int));
            break;
        case 'd':
        case 'i': {
            i64 v = longo ? __builtin_va_arg(args, i64) : __builtin_va_arg(args, int);
            if (v < 0) {
                escrever(&e, '-');
                escrever_inteiro(&e, (u64)(-v), 10, largura ? largura - 1 : 0, preenchimento);
            } else {
                escrever_inteiro(&e, (u64)v, 10, largura, preenchimento);
            }
            break;
        }
        case 'u': {
            u64 v = longo ? __builtin_va_arg(args, u64) : __builtin_va_arg(args, u32);
            escrever_inteiro(&e, v, 10, largura, preenchimento);
            break;
        }
        case 'x': {
            u64 v = longo ? __builtin_va_arg(args, u64) : __builtin_va_arg(args, u32);
            escrever_inteiro(&e, v, 16, largura, preenchimento);
            break;
        }
        case 'X': {
            u64 v = longo ? __builtin_va_arg(args, u64) : __builtin_va_arg(args, u32);
            char temp[24];
            int i = 0;
            const char *digitos = "0123456789ABCDEF";
            if (!v)
                temp[i++] = '0';
            while (v) {
                temp[i++] = digitos[v % 16];
                v /= 16;
            }
            while (i < largura)
                temp[i++] = preenchimento;
            while (i)
                escrever(&e, temp[--i]);
            break;
        }
        case 'p': {
            u64 v = (u64)__builtin_va_arg(args, void *);
            escrever_cadeia(&e, "0x");
            escrever_inteiro(&e, v, 16, 8, '0');
            break;
        }
        case '%':
            escrever(&e, '%');
            break;
        case 0:
            formato--;
            break;
        default:
            escrever(&e, '%');
            escrever(&e, *formato);
            break;
        }
        formato++;
    }
    if (e.limite)
        e.destino[MIN(e.escritos, e.limite - 1)] = 0;
    return (int)e.escritos;
}

int formatar(char *saida, tamanho_t max, const char *formato, ...)
{
    __builtin_va_list args;
    __builtin_va_start(args, formato);
    int n = formatar_lista(saida, max, formato, args);
    __builtin_va_end(args);
    return n;
}
