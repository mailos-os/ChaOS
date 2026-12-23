/* ==========================================================================
 * ChaOS / Mailos - Alocador de memória do núcleo
 * --------------------------------------------------------------------------
 * Lista encadeada de blocos com primeiro-ajuste. O monte cresce pedindo
 * intervalos contíguos de páginas ao FPM. Endereços são físicos e mapeados
 * por identidade.
 * ========================================================================== */
#include "monte.h"
#include "fpm.h"
#include "../lib/texto.h"
#include "../drivers/serial.h"

#define ASSINATURA 0x4D4F4E54u /* "MONT" */
#define ALINHAMENTO 16
#define CRESCIMENTO_MINIMO (1024 * 1024)

typedef struct bloco {
    u32 assinatura;
    u32 livre;
    tamanho_t tamanho; /* tamanho do conteúdo útil, em bytes */
    struct bloco *proximo;
} bloco_t;

static bloco_t *lista;
static u64 bytes_totais;
static u64 bytes_em_uso;

static int crescer(tamanho_t minimo);

static tamanho_t alinhar(tamanho_t valor)
{
    return (valor + ALINHAMENTO - 1) & ~(tamanho_t)(ALINHAMENTO - 1);
}

void monte_iniciar(void)
{
    lista = NULO;
    bytes_totais = 0;
    bytes_em_uso = 0;
    if (!crescer(64 * 1024))
        for (;;)
            ;
}

static int crescer(tamanho_t minimo)
{
    tamanho_t necessario = alinhar(minimo + sizeof(bloco_t));
    tamanho_t quantidade = necessario > CRESCIMENTO_MINIMO ? necessario : CRESCIMENTO_MINIMO;
    u64 paginas = (quantidade + TAMANHO_PAGINA - 1) / TAMANHO_PAGINA;
    u64 base = fpm_alocar_intervalo(paginas);
    if (!base)
        return 0;

    bloco_t *novo = (bloco_t *)base;
    novo->assinatura = ASSINATURA;
    novo->livre = 1;
    novo->tamanho = paginas * TAMANHO_PAGINA - sizeof(bloco_t);
    novo->proximo = NULO;

    if (!lista) {
        lista = novo;
    } else {
        bloco_t *atual = lista;
        while (atual->proximo)
            atual = atual->proximo;
        atual->proximo = novo;
    }
    bytes_totais += paginas * TAMANHO_PAGINA;
    return 1;
}

void *alocar(tamanho_t bytes)
{
    if (!bytes)
        return NULO;
    bytes = alinhar(bytes);

    for (int tentativa = 0; tentativa < 2; tentativa++) {
        for (bloco_t *atual = lista; atual; atual = atual->proximo) {
            if ((u64)atual < 0x100000 || (u64)atual >= 0x40000000) {
                serial_printf("[monte] CORRUPCAO heap: atual=%p lista=%p bytes=%u\n",
                              atual, lista, (u32)bytes);
                return NULO;
            }
            if (!atual->livre || atual->tamanho < bytes)
                continue;
            /* divide o bloco quando sobra espaço suficiente */
            if (atual->tamanho >= bytes + sizeof(bloco_t) + ALINHAMENTO) {
                bloco_t *resto = (bloco_t *)((u8 *)(atual + 1) + bytes);
                resto->assinatura = ASSINATURA;
                resto->livre = 1;
                resto->tamanho = atual->tamanho - bytes - sizeof(bloco_t);
                resto->proximo = atual->proximo;
                atual->proximo = resto;
                atual->tamanho = bytes;
            }
            atual->livre = 0;
            bytes_em_uso += atual->tamanho;
            return (void *)(atual + 1);
        }
        if (!crescer(bytes))
            return NULO;
    }
    return NULO;
}

void *alocar_zero(tamanho_t bytes)
{
    void *p = alocar(bytes);
    if (p)
        memoria_preencher(p, 0, bytes);
    return p;
}

void liberar(void *ponteiro)
{
    if (!ponteiro)
        return;
    bloco_t *bloco = (bloco_t *)ponteiro - 1;
    if (bloco->assinatura != ASSINATURA || bloco->livre)
        return;
    bloco->livre = 1;
    bytes_em_uso -= bloco->tamanho;

    /* junta blocos livres vizinhos */
    for (bloco_t *atual = lista; atual; atual = atual->proximo) {
        if ((u64)atual < 0x100000 || (u64)atual >= 0x40000000) {
            serial_printf("[monte] CORRUPCAO heap (liberar): atual=%p lista=%p\n", atual, lista);
            return;
        }
        if (atual->livre && atual->proximo && atual->proximo->livre) {
            atual->tamanho += atual->proximo->tamanho + sizeof(bloco_t);
            atual->proximo = atual->proximo->proximo;
        }
    }
}

u64 monte_bytes_em_uso(void)
{
    return bytes_em_uso;
}

u64 monte_bytes_totais(void)
{
    return bytes_totais;
}
