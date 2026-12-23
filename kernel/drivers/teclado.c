/* ==========================================================================
 * ChaOS / Mailos - Driver de teclado PS/2
 * --------------------------------------------------------------------------
 * Interpreta o conjunto de varredura 1 (scancodes) e mantém uma fila de
 * eventos. O layout é o padrão ABNT/americano sem acentuação (a interface é
 * toda em português; entrada com acentos chega em versões futuras).
 * ========================================================================== */
#include "teclado.h"
#include "../io.h"
#include "../arquitetura/idt.h"
#include "../arquitetura/pic.h"

#define PORTA_DADOS 0x60
#define PORTA_ESTADO 0x64
#define TAMANHO_FILA 128

static volatile evento_tecla_t fila[TAMANHO_FILA];
static volatile u32 inicio_fila;
static volatile u32 fim_fila;

static volatile u8 shift;
static volatile u8 ctrl;
static volatile u8 alt;
static volatile u8 caps;
static volatile u8 estendido;

static const char mapa_normal[128] = {
    0,    0x1B, '1',  '2',  '3',  '4',  '5',  '6',  '7',  '8',  '9',  '0',  '-',  '=',  0x08,
    '\t', 'q',  'w',  'e',  'r',  't',  'y',  'u',  'i',  'o',  'p',  '[',  ']',  '\n',
    0,    'a',  's',  'd',  'f',  'g',  'h',  'j',  'k',  'l',  ';',  '\'', '`',
    0,    '\\', 'z',  'x',  'c',  'v',  'b',  'n',  'm',  ',',  '.',  '/',  0,    '*',
    0,    ' ',  0,
};

static const char mapa_shift[128] = {
    0,    0x1B, '!',  '@',  '#',  '$',  '%',  '^',  '&',  '*',  '(',  ')',  '_',  '+',  0x08,
    '\t', 'Q',  'W',  'E',  'R',  'T',  'Y',  'U',  'I',  'O',  'P',  '{',  '}',  '\n',
    0,    'A',  'S',  'D',  'F',  'G',  'H',  'J',  'K',  'L',  ':',  '"',  '~',
    0,    '|',  'Z',  'X',  'C',  'V',  'B',  'N',  'M',  '<',  '>',  '?',  0,    '*',
    0,    ' ',  0,
};

static void enfileirar(u32 codigo)
{
    u32 proximo = (fim_fila + 1) % TAMANHO_FILA;
    if (proximo == inicio_fila)
        return; /* fila cheia: descarta */
    fila[fim_fila].codigo = codigo;
    fila[fim_fila].pressionada = 1;
    fila[fim_fila].shift = shift;
    fila[fim_fila].ctrl = ctrl;
    fila[fim_fila].alt = alt;
    fim_fila = proximo;
}

static u32 traduzir_estendida(u8 codigo)
{
    switch (codigo) {
    case 0x48: return TECLA_CIMA;
    case 0x50: return TECLA_BAIXO;
    case 0x4B: return TECLA_ESQUERDA;
    case 0x4D: return TECLA_DIREITA;
    case 0x53: return TECLA_DELETE;
    case 0x47: return TECLA_HOME;
    case 0x4F: return TECLA_FIM;
    default: return TECLA_VAZIA;
    }
}

static void tratar_scancode(u8 codigo)
{
    if (codigo == 0xE0) {
        estendido = 1;
        return;
    }

    u8 liberado = codigo & 0x80;
    u8 base = codigo & 0x7F;

    /* modificadores */
    switch (base) {
    case 0x2A:
    case 0x36:
        shift = !liberado;
        estendido = 0;
        return;
    case 0x1D:
        ctrl = !liberado;
        estendido = 0;
        return;
    case 0x38:
        alt = !liberado;
        estendido = 0;
        return;
    case 0x3A:
        if (!liberado)
            caps = !caps;
        estendido = 0;
        return;
    }

    if (liberado) {
        estendido = 0;
        return;
    }

    if (estendido) {
        u32 especial = traduzir_estendida(base);
        if (especial)
            enfileirar(especial);
        estendido = 0;
        return;
    }

    char c = shift ? mapa_shift[base] : mapa_normal[base];
    if (caps && c >= 'a' && c <= 'z')
        c = (char)(c - 'a' + 'A');
    else if (caps && c >= 'A' && c <= 'Z')
        c = (char)(c - 'A' + 'a');

    if (c)
        enfileirar((u32)c);
}

static void teclado_interrupcao(registradores_t *r)
{
    (void)r;
    u8 codigo = entrada_porta8(PORTA_DADOS);
    tratar_scancode(codigo);
}

void teclado_iniciar(void)
{
    shift = ctrl = alt = caps = estendido = 0;
    inicio_fila = fim_fila = 0;
    irq_registrar(1, teclado_interrupcao);
    pic_desmascarar(1);
}

int teclado_ler_evento(evento_tecla_t *evento)
{
    if (inicio_fila == fim_fila)
        return 0;
    evento->codigo = fila[inicio_fila].codigo;
    evento->pressionada = fila[inicio_fila].pressionada;
    evento->shift = fila[inicio_fila].shift;
    evento->ctrl = fila[inicio_fila].ctrl;
    evento->alt = fila[inicio_fila].alt;
    inicio_fila = (inicio_fila + 1) % TAMANHO_FILA;
    return 1;
}

u8 teclado_shift_pressionado(void)
{
    return shift;
}

u8 teclado_ctrl_pressionado(void)
{
    return ctrl;
}
