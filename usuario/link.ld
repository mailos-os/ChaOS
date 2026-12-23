/* Espaço do usuário - init do ChaOS */
ENTRY(cabecalho_usuario)

SECTIONS
{
    . = 0x400000;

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
        bss_inicio_usuario = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(16);
        bss_fim_usuario = .;
    }

    fim_usuario = .;
}
