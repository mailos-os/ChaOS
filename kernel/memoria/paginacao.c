/* ==========================================================================
 * ChaOS / Mailos - Paginação própria
 * --------------------------------------------------------------------------
 * Constrói tabelas de páginas de 4 níveis com páginas grandes de 2 MiB,
 * mapeando por identidade os primeiros 4 GiB. A faixa do framebuffer é
 * mapeada como não cacheável (PCD/PWT) para que escritas na tela cheguem
 * diretamente ao dispositivo.
 * ========================================================================== */
#include "paginacao.h"
#include "fpm.h"
#include "../io.h"
#include "../lib/texto.h"

#define PRESENTE 0x1ULL
#define ESCRITA 0x2ULL
#define GRANDE 0x80ULL
#define PCD 0x10ULL
#define PWT 0x8ULL

static u64 *pml4;
static u64 *pdpt;
static u64 *diretorios[4];
static u64 espaco_usado;

static void zerar_pagina(u64 *pagina)
{
    memoria_preencher(pagina, 0, TAMANHO_PAGINA);
}

void paginacao_iniciar(u64 framebuffer, u64 tamanho_framebuffer)
{
    pml4 = (u64 *)fpm_alocar_pagina();
    pdpt = (u64 *)fpm_alocar_pagina();
    zerar_pagina(pml4);
    zerar_pagina(pdpt);
    espaco_usado = 2 * TAMANHO_PAGINA;

    pml4[0] = (u64)pdpt | PRESENTE | ESCRITA;

    for (int i = 0; i < 4; i++) {
        diretorios[i] = (u64 *)fpm_alocar_pagina();
        zerar_pagina(diretorios[i]);
        espaco_usado += TAMANHO_PAGINA;
        pdpt[i] = (u64)diretorios[i] | PRESENTE | ESCRITA;
        for (int j = 0; j < 512; j++) {
            u64 endereco = ((u64)i * 0x40000000ULL) + ((u64)j * 0x200000ULL);
            diretorios[i][j] = endereco | PRESENTE | ESCRITA | GRANDE;
        }
    }

    /* framebuffer: páginas não cacheáveis */
    u64 inicio = framebuffer / 0x200000ULL;
    u64 fim = (framebuffer + tamanho_framebuffer + 0x1FFFFFULL) / 0x200000ULL;
    for (u64 pagina = inicio; pagina < fim; pagina++) {
        u64 indice_pdpt = pagina / 512;
        u64 indice_pd = pagina % 512;
        if (indice_pdpt < 4)
            diretorios[indice_pdpt][indice_pd] |= PCD | PWT;
    }

    escrever_cr3((u64)pml4);
}

u64 paginacao_espaco_usado(void)
{
    return espaco_usado;
}
