/* ==========================================================================
 * ChaOS / Mailos - Núcleo: inicialização do sistema
 * ========================================================================== */
#include "tipos.h"
#include "io.h"
#include "informacao_boot.h"
#include "versao.h"
#include "drivers/serial.h"
#include "drivers/video.h"
#include "drivers/teclado.h"
#include "drivers/mouse.h"
#include "arquitetura/gdt.h"
#include "arquitetura/idt.h"
#include "arquitetura/temporizador.h"
#include "memoria/fpm.h"
#include "memoria/monte.h"
#include "memoria/paginacao.h"
#include "sistema_arquivos/vfs.h"
#include "processos/processo.h"
#include "processos/tarefas.h"
#include "ui/ui.h"
#include "ui/fonte.h"

extern u8 fim_nucleo[];

void kmain(informacao_boot_t *info)
{
    serial_iniciar();
    serial_printf("\n============================================\n");
    serial_printf(" %s - codinome %s\n", CHAOS_VERSAO_COMPLETA, CHAOS_CODINOME);
    serial_printf("============================================\n");

    if (!info || info->magia != MAGIA_BOOTINFO) {
        serial_printf("ERRO: informação de boot inválida.\n");
        for (;;)
            __asm__ volatile("hlt");
    }

    serial_printf("Núcleo: %u bytes | vídeo %ux%u (%u bpp)\n", info->nucleo_tamanho,
                  info->largura, info->altura, info->bits_por_pixel);

    /* --- arquitetura --- */
    gdt_iniciar();
    idt_iniciar();
    temporizador_iniciar();

    /* --- memória --- */
    fpm_iniciar((const void *)(u64)info->mapa_ptr, info->mapa_qtd, (u64)fim_nucleo);
    monte_iniciar();
    paginacao_iniciar(info->framebuffer, (u64)info->pitch * info->altura);

    /* --- vídeo e entrada --- */
    video_iniciar(info->framebuffer, info->largura, info->altura, info->pitch,
                  info->bits_por_pixel);
    fonte_iniciar();
    teclado_iniciar();
    mouse_definir_limites((int)video_largura(), (int)video_altura());
    mouse_iniciar();

    /* --- arquivos e processos --- */
    if (!vfs_iniciar())
        serial_printf("AVISO: falha ao montar o MAFS.\n");
    processos_iniciar();
    tarefas_iniciar();

    habilitar_interrupcoes();

    /* --- interface gráfica --- */
    ui_iniciar();
    ui_executar();
}
