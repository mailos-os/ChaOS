/* ==========================================================================
 * ChaOS / Mailos - Chamadas de sistema (núcleo)
 * --------------------------------------------------------------------------
 * Fronteira entre espaço do usuário e núcleo. O espaço do usuário invoca
 * estas rotinas via INT 0x80 (rax = número, rdi/rsi/rdx/r10/r8 = args).
 * Nesta etapa o "espaço do usuário" roda em anel 0 como processo separado,
 * mas a interface é exclusivamente por syscall — preparando a migração para
 * anel 3.
 * ========================================================================== */
#include "syscall.h"
#include "drivers/serial.h"
#include "drivers/video.h"
#include "drivers/teclado.h"
#include "drivers/mouse.h"
#include "arquitetura/temporizador.h"
#include "memoria/monte.h"
#include "sistema_arquivos/vfs.h"
#include "processos/processo.h"
#include "lib/texto.h"
#include "io.h"
#include "drivers/rtc.h"
#include "memoria/fpm.h"
#include "memoria/paginacao.h"
#include "processos/tarefas.h"

static void sys_serial_escrever(registradores_t *r)
{
    const char *texto = (const char *)r->rdi;
    u32 tamanho = (u32)r->rsi;
    if (!texto)
        return;
    for (u32 i = 0; i < tamanho && texto[i]; i++)
        serial_escrever_caractere(texto[i]);
}

static void sys_fb_info(registradores_t *r)
{
    syscall_fb_info_t *info = (syscall_fb_info_t *)r->rdi;
    if (!info)
        return;
    video_info_t *v = video_info();
    info->endereco = (u64)(u64)v->pixels;
    info->largura = (u32)v->largura;
    info->altura = (u32)v->altura;
    info->passo = (u32)v->passo;
    info->bytes_por_pixel = 4;
    info->tamanho_bytes = (u64)v->passo * (u64)v->altura * 4;
    r->rax = 0;
}

static void sys_vfs_listar(registradores_t *r)
{
    const char *caminho = (const char *)r->rdi;
    vfs_entrada_t *saida = (vfs_entrada_t *)r->rsi;
    int maximo = (int)r->rdx;
    r->rax = (u64)vfs_listar(caminho, saida, maximo);
}

void syscall_tratar(registradores_t *r)
{
    switch (r->rax) {
    case SYS_SAIR:
        finalizar_processo_atual();
        return;

    case SYS_CEDER:
        escalonar();
        r->rax = 0;
        return;

    case SYS_ESPERAR_MS:
        temporizador_aguardar_ms((u32)r->rdi);
        r->rax = 0;
        return;

    case SYS_REINICIAR:
        saida_porta8(0x64, 0xFE);
        for(;;) __asm__ volatile("hlt");
        return;

    case SYS_DESLIGAR:
        /* QEMU / Bochs */
        saida_porta16(0x604, 0x2000);
        saida_porta16(0xB004, 0x2000);
        for(;;) __asm__ volatile("hlt");
        return;

    case SYS_TEMPO_MS:
        r->rax = (u64)(temporizador_tiques() * 1000 / TEMPORIZADOR_FREQUENCIA);
        return;

    case SYS_SERIAL_ESCREVER:
        sys_serial_escrever(r);
        r->rax = 0;
        return;

    case SYS_FB_INFO:
        sys_fb_info(r);
        return;

    case SYS_FB_APRESENTAR:
        video_apresentar();
        r->rax = 0;
        return;

    case SYS_FB_APRESENTAR_REGIAO:
        video_apresentar_regiao((int)r->rdi, (int)r->rsi, (int)r->rdx, (int)r->r10);
        r->rax = 0;
        return;

    case SYS_TECLADO_LER:
        r->rax = (u64)teclado_ler_evento((evento_tecla_t *)r->rdi);
        return;

    case SYS_MOUSE_LER:
        r->rax = (u64)mouse_ler_evento((evento_mouse_t *)r->rdi);
        return;

    case SYS_MOUSE_ESTADO: {
        estado_mouse_t *e = (estado_mouse_t *)r->rdi;
        if (e)
            *e = mouse_estado();
        r->rax = 0;
        return;
    }

    case SYS_MOUSE_SENSIBILIDADE:
        r->rax = (u64)mouse_sensibilidade();
        return;

    case SYS_MOUSE_DEFINIR_SENSIBILIDADE:
        mouse_definir_sensibilidade((int)r->rdi);
        r->rax = 0;
        return;

    case SYS_RTC_OBTER:
        if ((void *)r->rdi)
            rtc_obter((data_hora_t *)r->rdi);
        r->rax = 0;
        return;

    case SYS_RTC_SEGUNDO:
        r->rax = (u64)rtc_segundo();
        return;

    case SYS_SISTEMA_INFO: {
        syscall_sistema_info_t *si = (syscall_sistema_info_t *)r->rdi;
        if (si) {
            si->paginas_totais = fpm_paginas_totais();
            si->paginas_livres = fpm_paginas_livres();
            si->monte_total = (u64)monte_bytes_totais();
            si->monte_usado = (u64)monte_bytes_em_uso();
            si->paginacao_bytes = (u64)paginacao_espaco_usado();
            si->uptime_segundos = (u64)temporizador_uptime_segundos();
            si->tiques = (u64)temporizador_tiques();
            si->processos = (u32)processo_quantidade();
            si->tarefas_execucoes = (u32)tarefas_contador();
        }
        r->rax = 0;
        return;
    }

    case SYS_PROC_INFO: {
        int indice = (int)r->rdi;
        syscall_proc_info_t *pi = (syscall_proc_info_t *)r->rsi;
        if (!pi || indice < 0) { r->rax = (u64)-1; return; }
        processo_t *p = processo_primeiro();
        int total = processo_quantidade();
        if (indice >= total || !p) { r->rax = (u64)-1; return; }
        for (int i = 0; i < indice; i++) {
            p = processo_proximo(p);
            if (!p) { r->rax = (u64)-1; return; }
        }
        pi->pid = processo_pid(p);
        const char *nome = processo_nome(p);
        int n = 0;
        while (nome && nome[n] && n < 31) { pi->nome[n] = nome[n]; n++; }
        pi->nome[n] = 0;
        pi->estado = processo_estado(p);
        r->rax = 0;
        return;
    }

    case SYS_ALOCAR:
        r->rax = (u64)alocar((tamanho_t)r->rdi);
        return;

    case SYS_LIBERAR:
        liberar((void *)r->rdi);
        r->rax = 0;
        return;

    case SYS_VFS_CRIAR_ARQUIVO:
        r->rax = vfs_criar_arquivo((const char *)r->rdi);
        return;

    case SYS_VFS_CRIAR_DIRETORIO:
        r->rax = (u64)vfs_criar_diretorio((const char *)r->rdi);
        return;

    case SYS_VFS_ESCREVER:
        r->rax = (u64)vfs_escrever((const char *)r->rdi, (const void *)r->rsi, (u32)r->rdx);
        return;

    case SYS_VFS_LER:
        r->rax = vfs_ler((const char *)r->rdi, (void *)r->rsi, (u32)r->rdx);
        return;

    case SYS_VFS_TAMANHO:
        r->rax = 0; /* não implementado */
        return;

    case SYS_VFS_EH_DIRETORIO:
        r->rax = (u64)-1; /* não implementado */
        return;

    case SYS_VFS_LISTAR:
        sys_vfs_listar(r);
        return;

    case SYS_VFS_EXISTE:
        r->rax = (u64)vfs_existe((const char *)r->rdi);
        return;

    case SYS_VFS_REMOVER:
        r->rax = (u64)vfs_remover((const char *)r->rdi);
        return;

    case SYS_VFS_MOVER:
        r->rax = (u64)vfs_mover((const char *)r->rdi, (const char *)r->rsi);
        return;

    case SYS_VFS_RENOMEAR:
        r->rax = (u64)vfs_renomear((const char *)r->rdi, (const char *)r->rsi);
        return;

    default:
        serial_printf("[syscall] numero desconhecido: %u\n", (u32)r->rax);
        r->rax = (u64)-1;
        return;
    }
}
