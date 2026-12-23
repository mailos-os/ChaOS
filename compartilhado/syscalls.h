/* ==========================================================================
 * ChaOS / Mailos - Números de chamadas de sistema (compartilhado)
 * --------------------------------------------------------------------------
 * Interface entre espaço do usuário e núcleo. Ambos os lados incluem este
 * arquivo; ele é a fronteira estável do sistema.
 * ========================================================================== */
#ifndef CHAOS_SYSCALLS_H
#define CHAOS_SYSCALLS_H

#include "tipos.h"

/* Processo / controle */
#define SYS_SAIR                    0
#define SYS_CEDER                   1
#define SYS_ESPERAR_MS              2
#define SYS_TEMPO_MS                3
#define SYS_REINICIAR               4
#define SYS_DESLIGAR                5

/* Saída de diagnóstico */
#define SYS_SERIAL_ESCREVER         10

/* Vídeo / framebuffer */
#define SYS_FB_INFO                 20
#define SYS_FB_APRESENTAR           21
#define SYS_FB_APRESENTAR_REGIAO    22

/* Entrada */
#define SYS_TECLADO_LER             30
#define SYS_MOUSE_LER               31
#define SYS_MOUSE_ESTADO            32
#define SYS_MOUSE_SENSIBILIDADE     33
#define SYS_MOUSE_DEFINIR_SENSIBILIDADE 34

/* Relógio */
#define SYS_RTC_OBTER               35
#define SYS_RTC_SEGUNDO             36

/* Informações do sistema (para monitor/diagnóstico) */
#define SYS_SISTEMA_INFO            37
#define SYS_PROC_INFO               38

/* Memória (espaço do usuário) */
#define SYS_ALOCAR                  40
#define SYS_LIBERAR                 41

/* Sistema de arquivos */
#define SYS_VFS_CRIAR_ARQUIVO       50
#define SYS_VFS_CRIAR_DIRETORIO     51
#define SYS_VFS_ESCREVER            52
#define SYS_VFS_LER                 53
#define SYS_VFS_TAMANHO             54
#define SYS_VFS_EH_DIRETORIO        55
#define SYS_VFS_LISTAR              56
#define SYS_VFS_EXISTE              57
#define SYS_VFS_REMOVER             58
#define SYS_VFS_MOVER               59
#define SYS_VFS_RENOMEAR            60

typedef struct {
    u64 endereco;      /* endereço virtual do buffer de desenho (backbuffer) */
    u32 largura;
    u32 altura;
    u32 passo;         /* pixels por linha */
    u32 bytes_por_pixel;
    u64 tamanho_bytes; /* tamanho do buffer traseiro */
} syscall_fb_info_t;

typedef struct {
    u64 paginas_totais;
    u64 paginas_livres;
    u64 monte_total;
    u64 monte_usado;
    u64 paginacao_bytes;
    u64 uptime_segundos;
    u64 tiques;
    u32 processos;
    u32 tarefas_execucoes;
} syscall_sistema_info_t;

typedef struct {
    u64 pid;
    char nome[32];
    u8 estado;
} syscall_proc_info_t;

#endif
