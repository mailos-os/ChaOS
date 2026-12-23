/* ==========================================================================
 * ChaOS / Mailos - Script de ligação do núcleo
 * --------------------------------------------------------------------------
 * O núcleo é ligado para ser carregado em 0x100000 (1 MiB), com o cabeçalho
 * de inicialização sempre no começo do binário.
 * ========================================================================== */
ENTRY(cabecalho_nucleo)

SECTIONS
{
    . = 0x100000;

    .text : {
        KEEP(*(.cabecalho))
        *(.text*)
    }

    .rodata : {
        *(.rodata*)
    }

    .data : {
        *(.data*)
    }

    .bss : {
        bss_inicio = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(16);
        bss_fim = .;
    }

    fim_nucleo = .;
}
