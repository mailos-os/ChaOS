/* ==========================================================================
 * ChaOS / Mailos - Driver de mouse PS/2 (IRQ 12)
 * ========================================================================== */
#include "mouse.h"
#include "../io.h"
#include "../arquitetura/idt.h"
#include "../arquitetura/pic.h"

#define PORTA_DADOS 0x60
#define PORTA_ESTADO 0x64
#define TAMANHO_FILA 64

#define CURSOR_LARGURA 12
#define CURSOR_ALTURA 18
#define SENSIBILIDADE_MINIMA 1
#define SENSIBILIDADE_MAXIMA 4
#define LIMIAR_ACELERACAO 8     /* contagens por pacote em que a aceleração começa */
#define ACELERACAO_MAXIMA 8     /* multiplicador teto em movimentos rápidos */

static volatile int posicao_x;
static volatile int posicao_y;
static volatile u8 botoes_atuais;
static volatile u8 pacote[3];
static volatile u8 indice_pacote;

static volatile evento_mouse_t fila[TAMANHO_FILA];
static volatile u32 inicio_fila;
static volatile u32 fim_fila;

static int limite_largura = 1024;
static int limite_altura = 768;
static int sensibilidade = 3; /* multiplicador do movimento do ponteiro (mais fluido) */

/* Multiplicador de um pacote: base na sensibilidade escolhida; movimentos
 * rápidos (acima do limiar) ganham aceleração suave, subindo 1x a cada 4
 * contagens extras, com teto. Mesmo valor para os dois eixos: sem distorção. */
static int multiplicador_movimento(int magnitude)
{
    int mult = sensibilidade;
    if (magnitude > LIMIAR_ACELERACAO)
        mult += (magnitude - LIMIAR_ACELERACAO) / 4;
    if (mult > ACELERACAO_MAXIMA)
        mult = ACELERACAO_MAXIMA;
    return mult;
}

void mouse_definir_sensibilidade(int valor)
{
    if (valor < SENSIBILIDADE_MINIMA)
        valor = SENSIBILIDADE_MINIMA;
    if (valor > SENSIBILIDADE_MAXIMA)
        valor = SENSIBILIDADE_MAXIMA;
    sensibilidade = valor;
}

int mouse_sensibilidade(void)
{
    return sensibilidade;
}

static void esperar_entrada(void)
{
    for (int i = 0; i < 100000; i++)
        if (!(entrada_porta8(PORTA_ESTADO) & 2))
            return;
}

static void esperar_saida(void)
{
    for (int i = 0; i < 100000; i++)
        if (entrada_porta8(PORTA_ESTADO) & 1)
            return;
}

static u8 ler_dado(void)
{
    esperar_saida();
    return entrada_porta8(PORTA_DADOS);
}

static void enviar_ao_mouse(u8 dado)
{
    esperar_entrada();
    saida_porta8(PORTA_ESTADO, 0xD4);
    esperar_entrada();
    saida_porta8(PORTA_DADOS, dado);
    (void)ler_dado(); /* confirmação (ACK) */
}

static void enfileirar(u8 botao, u8 pressionado)
{
    u32 proximo = (fim_fila + 1) % TAMANHO_FILA;
    if (proximo == inicio_fila)
        return;
    fila[fim_fila].x = posicao_x;
    fila[fim_fila].y = posicao_y;
    fila[fim_fila].botao = botao;
    fila[fim_fila].pressionado = pressionado;
    fim_fila = proximo;
}

static void processar_botoes(u8 novos)
{
    for (u8 b = 0; b < 3; b++) {
        u8 antes = (botoes_atuais >> b) & 1;
        u8 agora = (novos >> b) & 1;
        if (antes != agora)
            enfileirar(b, agora);
    }
    botoes_atuais = novos;
}

static void esperar_pouco(void)
{
    for (volatile int i = 0; i < 2000000; i++)
        __asm__ volatile("pause");
}

static void esvaziar_buffer(void)
{
    while (entrada_porta8(PORTA_ESTADO) & 1)
        (void)entrada_porta8(PORTA_DADOS);
}

static void mouse_interrupcao(registradores_t *r)
{
    (void)r;
    u8 dado = entrada_porta8(PORTA_DADOS);

    if (indice_pacote == 0) {
        /* primeiro byte: o bit 3 sempre vem ligado em pacotes válidos */
        if (!(dado & 0x08))
            return;
        if ((dado & 0xC0) == 0xC0)
            return; /* estouro em ambos os eixos: descarta */
    }

    pacote[indice_pacote++] = dado;
    if (indice_pacote < 3)
        return;
    indice_pacote = 0;

    u8 sinalizadores = pacote[0];
    int dx = pacote[1] - ((sinalizadores & 0x10) ? 256 : 0);
    int dy = pacote[2] - ((sinalizadores & 0x20) ? 256 : 0);

    /* Aceleração: mesma proporção nos dois eixos para não distorcer o traço */
    int magnitude = dx < 0 ? -dx : dx;
    int magnitude_y = dy < 0 ? -dy : dy;
    if (magnitude_y > magnitude)
        magnitude = magnitude_y;
    int mult = multiplicador_movimento(magnitude);

    posicao_x += dx * mult;
    posicao_y -= dy * mult;
    if (posicao_x < 0)
        posicao_x = 0;
    if (posicao_y < 0)
        posicao_y = 0;
    if (posicao_x >= limite_largura)
        posicao_x = limite_largura - 1;
    if (posicao_y >= limite_altura)
        posicao_y = limite_altura - 1;

    processar_botoes(sinalizadores & 0x07);
}

void mouse_iniciar(void)
{
    posicao_x = limite_largura / 2;
    posicao_y = limite_altura / 2;
    botoes_atuais = 0;
    indice_pacote = 0;
    inicio_fila = fim_fila = 0;

    esvaziar_buffer();

    esperar_entrada();
    saida_porta8(PORTA_ESTADO, 0xA8); /* habilita a porta auxiliar */

    esperar_entrada();
    saida_porta8(PORTA_ESTADO, 0x20); /* lê o byte de configuração */
    u8 configuracao = ler_dado();
    configuracao |= 0x02;   /* habilita IRQ12 */
    configuracao &= ~0x20;  /* habilita o relógio do mouse */
    esperar_entrada();
    saida_porta8(PORTA_ESTADO, 0x60);
    esperar_entrada();
    saida_porta8(PORTA_DADOS, configuracao);

    enviar_ao_mouse(0xF6); /* configurações padrão */
    enviar_ao_mouse(0xE8); /* resolução */
    enviar_ao_mouse(0x03); /* máxima (8 contagens por mm) */
    enviar_ao_mouse(0xF3); /* taxa de amostragem */
    enviar_ao_mouse(200);  /* 200 amostras por segundo */
    enviar_ao_mouse(0xF4); /* habilita envio de dados */

    /* espera o ACK final e qualquer dado pendente antes de ligar a IRQ */
    esperar_pouco();
    esvaziar_buffer();
    esperar_pouco();
    esvaziar_buffer();

    irq_registrar(12, mouse_interrupcao);
    pic_desmascarar(12);
}

void mouse_definir_limites(int largura, int altura)
{
    limite_largura = largura;
    limite_altura = altura;
    if (posicao_x >= largura)
        posicao_x = largura - 1;
    if (posicao_y >= altura)
        posicao_y = altura - 1;
}

estado_mouse_t mouse_estado(void)
{
    estado_mouse_t estado;
    estado.x = posicao_x;
    estado.y = posicao_y;
    estado.botoes = botoes_atuais;
    return estado;
}

int mouse_ler_evento(evento_mouse_t *evento)
{
    if (inicio_fila == fim_fila)
        return 0;
    evento->x = fila[inicio_fila].x;
    evento->y = fila[inicio_fila].y;
    evento->botao = fila[inicio_fila].botao;
    evento->pressionado = fila[inicio_fila].pressionado;
    inicio_fila = (inicio_fila + 1) % TAMANHO_FILA;
    return 1;
}
