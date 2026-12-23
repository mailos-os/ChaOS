/* ==========================================================================
 * ChaOS / Mailos - Núcleo: inicialização do sistema
 * --------------------------------------------------------------------------
 * Pilar 1 (bootloader) já entregou o controle aqui. O núcleo inicializa o
 * hardware e os serviços, e então transfere o controle ao Pilar 3: o espaço
 * do usuário (interface), carregado como arquivo separado pelo bootloader.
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

extern u8 fim_nucleo[];

static void iniciar_espaco_usuario(informacao_boot_t *info)
{
    u32 endereco = info->usuario_endereco;
    u32 tamanho = info->usuario_tamanho;

    serial_printf("[nucleo] espaço do usuário: %u bytes em %p\n",
                  tamanho, (void *)(u64)endereco);

    if (endereco == 0 || tamanho == 0) {
        serial_printf("[nucleo] ERRO: espaço do usuário não carregado pelo bootloader.\n");
        return;
    }

    serial_printf("[nucleo] transferindo controle ao espaço do usuário...\n");

    /* Ponto de entrada: início do binário (cabeçalho faz jmp para _start). */
    void (*entrada)(void) = (void (*)(void))(u64)endereco;
    entrada();

    serial_printf("[nucleo] espaço do usuário retornou (inesperado).\n");
}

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
    /* Reserva até o fim do núcleo E até o fim do espaço do usuário (carregado
     * pelo bootloader em 0x400000), para o FPM não reutilizar essa região. */
    u64 reservado_ate = (u64)fim_nucleo;
    if (info->usuario_endereco && info->usuario_tamanho) {
        u64 fim_usuario = (u64)info->usuario_endereco + (u64)info->usuario_tamanho;
        if (fim_usuario > reservado_ate)
            reservado_ate = fim_usuario;
    }
    fpm_iniciar((const void *)(u64)info->mapa_ptr, info->mapa_qtd, reservado_ate);
    monte_iniciar();
    paginacao_iniciar(info->framebuffer, (u64)info->pitch * info->altura);

    /* --- vídeo e entrada --- */
    video_iniciar(info->framebuffer, info->largura, info->altura, info->pitch,
                  info->bits_por_pixel);
    serial_printf("[nucleo] fb=%x pitch=%u %ux%u bpp=%u\n",
                  (u32)info->framebuffer, info->pitch, info->largura, info->altura,
                  info->bits_por_pixel);
    teclado_iniciar();
    mouse_definir_limites((int)video_largura(), (int)video_altura());
    mouse_iniciar();

    /* --- arquivos e processos --- */
    if (!vfs_iniciar())
        serial_printf("AVISO: falha ao montar o MAFS.\n");
    processos_iniciar();
    /* tarefas de kernel podem ser iniciadas aqui quando houver escalonamento
     * seguro com o espaço do usuário; por enquanto o init do usuário roda. */

    habilitar_interrupcoes();

    /* --- pilar 3: espaço do usuário (interface) --- */
    iniciar_espaco_usuario(info);

    /* Se o espaço do usuário sair, o núcleo permanece em espera. */
    for (;;)
        __asm__ volatile("hlt");
}
