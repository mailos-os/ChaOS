/* ==========================================================================
 * ChaOS / Mailos - Informação entregue pelo carregador ao núcleo
 * --------------------------------------------------------------------------
 * O estágio 2 monta esta estrutura em 0x6000 e passa o endereço em RDI.
 * ========================================================================== */
#ifndef CHAOS_INFORMACAO_BOOT_H
#define CHAOS_INFORMACAO_BOOT_H

#include "tipos.h"

#define MAGIA_BOOTINFO 0x4C49414D /* "MAIL" */

typedef struct EMPACOTADO {
    u32 magia;
    u32 versao;
    u64 framebuffer;
    u32 largura;
    u32 altura;
    u32 pitch;
    u32 bits_por_pixel;
    u32 mapa_ptr;
    u32 mapa_qtd;
    u32 nucleo_tamanho;
    u32 reservado;
    u32 usuario_endereco; /* endereço físico onde o init do usuário foi carregado */
    u32 usuario_tamanho;  /* tamanho do binário do usuário em bytes */
} informacao_boot_t;

/* Entrada do mapa de memória (E820 da BIOS) */
typedef struct EMPACOTADO {
    u64 base;
    u64 tamanho;
    u32 tipo;
    u32 atributos;
} entrada_mapa_t;

#define MEMORIA_DISPONIVEL 1
#define MEMORIA_RESERVADA 2
#define MEMORIA_ACPI_RECLAIM 3
#define MEMORIA_ACPI_NVS 4
#define MEMORIA_MA_UTILIZAVEL 5

#endif
