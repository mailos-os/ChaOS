/* ==========================================================================
 * ChaOS / Mailos - Gerenciador de páginas físicas (FPM)
 * --------------------------------------------------------------------------
 * Bitmap de 4 KiB por página cobrindo os primeiros 1 GiB de memória física.
 * A memória disponível é descoberta pelo mapa E820 entregue pelo carregador.
 * As páginas ocupadas pelo núcleo e pelas estruturas de inicialização são
 * reservadas. A primeira versão gerencia até 1 GiB (todo o espaço é mapeado
 * por identidade nessa faixa).
 * ========================================================================== */
#include "fpm.h"
#include "../informacao_boot.h"
#include "../lib/texto.h"

#define LIMITE_MEMORIA (1024ULL * 1024 * 1024)
#define MAX_PAGINAS (LIMITE_MEMORIA / TAMANHO_PAGINA)

static u32 bitmap[MAX_PAGINAS / 32];
static u64 paginas_livres;
static u64 paginas_totais;

static int pagina_usada(u64 i)
{
    return (bitmap[i / 32] >> (i % 32)) & 1;
}

static void marcar_usada(u64 i)
{
    if (!pagina_usada(i)) {
        bitmap[i / 32] |= (1u << (i % 32));
        if (paginas_livres)
            paginas_livres--;
    }
}

static void marcar_livre(u64 i)
{
    if (pagina_usada(i)) {
        bitmap[i / 32] &= ~(1u << (i % 32));
        paginas_livres++;
    }
}

void fpm_iniciar(const void *mapa, u32 quantidade, u64 fim_do_nucleo)
{
    const entrada_mapa_t *entradas = mapa;

    memoria_preencher(bitmap, 0xFF, sizeof(bitmap)); /* tudo ocupado */
    paginas_livres = 0;

    for (u32 i = 0; i < quantidade; i++) {
        if (entradas[i].tipo != MEMORIA_DISPONIVEL)
            continue;
        u64 base = entradas[i].base;
        u64 fim = base + entradas[i].tamanho;
        if (base >= LIMITE_MEMORIA)
            continue;
        if (fim > LIMITE_MEMORIA)
            fim = LIMITE_MEMORIA;
        u64 primeira = (base + TAMANHO_PAGINA - 1) / TAMANHO_PAGINA;
        u64 ultima = fim / TAMANHO_PAGINA;
        for (u64 p = primeira; p < ultima; p++)
            marcar_livre(p);
    }

    paginas_totais = paginas_livres; /* memória realmente disponível */

    /* reserva tudo que fica abaixo do fim do núcleo (vetores, boot info,
     * próprio código do núcleo e suas estruturas estáticas) */
    u64 paginas_nucleo = (fim_do_nucleo + TAMANHO_PAGINA - 1) / TAMANHO_PAGINA;
    for (u64 p = 0; p < paginas_nucleo; p++)
        marcar_usada(p);
}

u64 fpm_alocar_pagina(void)
{
    for (u64 i = 0; i < MAX_PAGINAS; i++) {
        if (!pagina_usada(i)) {
            marcar_usada(i);
            return i * TAMANHO_PAGINA;
        }
    }
    return 0;
}

u64 fpm_alocar_intervalo(u64 paginas)
{
    u64 inicio = 0;
    u64 contagem = 0;
    for (u64 i = 0; i < MAX_PAGINAS; i++) {
        if (!pagina_usada(i)) {
            if (!contagem)
                inicio = i;
            contagem++;
            if (contagem == paginas) {
                for (u64 p = inicio; p < inicio + paginas; p++)
                    marcar_usada(p);
                return inicio * TAMANHO_PAGINA;
            }
        } else {
            contagem = 0;
        }
    }
    return 0;
}

void fpm_liberar_pagina(u64 endereco)
{
    u64 i = endereco / TAMANHO_PAGINA;
    if (i < MAX_PAGINAS)
        marcar_livre(i);
}

void fpm_liberar_intervalo(u64 endereco, u64 paginas)
{
    for (u64 p = 0; p < paginas; p++)
        fpm_liberar_pagina(endereco + p * TAMANHO_PAGINA);
}

u64 fpm_paginas_livres(void)
{
    return paginas_livres;
}

u64 fpm_paginas_totais(void)
{
    return paginas_totais;
}
