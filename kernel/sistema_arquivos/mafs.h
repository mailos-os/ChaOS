/* ==========================================================================
 * ChaOS / Mailos - MAFS (Mailos File System)
 * --------------------------------------------------------------------------
 * Sistema de arquivos próprio do ChaOS. Estrutura:
 *   bloco 0            superbloco
 *   bloco 1            bitmap de blocos
 *   bloco 2            bitmap de inodes
 *   blocos 3..N        tabela de inodes
 *   blocos N+1..       dados (arquivos e diretórios)
 *
 * Diretórios são arquivos compostos por entradas de 32 bytes. Arquivos usam
 * 10 blocos diretos + 1 bloco indireto simples.
 * ========================================================================== */
#ifndef CHAOS_MAFS_H
#define CHAOS_MAFS_H

#include "../tipos.h"

#define MAFS_MAGIA 0x5346414Du /* "MAFS" */
#define MAFS_VERSAO 1
#define MAFS_TAMANHO_BLOCO 1024
#define MAFS_MAX_NOME 27
#define MAFS_BLOCOS_DIRETOS 10
#define MAFS_TIPO_LIVRE 0
#define MAFS_TIPO_ARQUIVO 1
#define MAFS_TIPO_DIRETORIO 2

typedef struct EMPACOTADO {
    u32 magia;
    u32 versao;
    u32 tamanho_bloco;
    u32 total_blocos;
    u32 blocos_livres;
    u32 total_inodes;
    u32 inodes_livres;
    u32 bloco_bitmap_inodes;
    u32 bloco_bitmap_blocos;
    u32 bloco_tabela_inodes;
    u32 inode_raiz;
    u32 reservado[5];
} mafs_superbloco_t;

typedef struct EMPACOTADO {
    u32 usado;
    u8 tipo;
    u8 permissoes;
    u16 reservado;
    u32 tamanho;
    u32 blocos[MAFS_BLOCOS_DIRETOS];
    u32 bloco_indireto;
    u32 criado;
    u32 modificado;
} mafs_inode_t;

typedef struct EMPACOTADO {
    u32 inode;
    char nome[28];
} mafs_entrada_t;

typedef struct {
    char nome[28];
    u32 inode;
    u32 tamanho;
    u8 tipo;
} mafs_info_t;

int mafs_formatar(u8 *disco, u32 tamanho_bytes, const char *rotulo);
int mafs_montar(u8 *disco, u32 tamanho_bytes);
int mafs_ler_inode(u32 numero, mafs_inode_t *saida);
u32 mafs_inode_raiz(void);
u32 mafs_criar(u32 diretorio, const char *nome, u8 tipo);
int mafs_localizar(u32 diretorio, const char *nome, u32 *inode);
int mafs_ler_arquivo(u32 inode, void *destino, u32 tamanho, u32 deslocamento);
int mafs_escrever_arquivo(u32 inode, const void *dados, u32 tamanho, u32 deslocamento);
int mafs_remover(u32 diretorio, const char *nome);
int mafs_mover(u32 dir_origem, const char *nome, u32 dir_destino);
int mafs_renomear(u32 diretorio, const char *nome, const char *nome_novo);
int mafs_listar(u32 diretorio, mafs_info_t *saida, int maximo);

#endif
