/* ==========================================================================
 * ChaOS / Mailos - Camada de Sistema de Arquivos Virtual (VFS)
 * --------------------------------------------------------------------------
 * Oferece caminhos no estilo "/pasta/arquivo" sobre o MAFS. Nesta versão o
 * MAFS é montado em um disco residente em memória; a mesma camada servirá
 * para discos ATA quando o driver for adicionado.
 * ========================================================================== */
#ifndef CHAOS_VFS_H
#define CHAOS_VFS_H

#include "../tipos.h"

#define VFS_MAX_NOME 28

typedef struct {
    char nome[VFS_MAX_NOME];
    u32 tamanho;
    u8 tipo;
} vfs_entrada_t;

int vfs_iniciar(void);
int vfs_criar_diretorio(const char *caminho);
u32 vfs_criar_arquivo(const char *caminho);
int vfs_ler(const char *caminho, void *destino, u32 tamanho);
int vfs_escrever(const char *caminho, const void *dados, u32 tamanho);
int vfs_listar(const char *caminho, vfs_entrada_t *saida, int maximo);
int vfs_existe(const char *caminho);
int vfs_remover(const char *caminho);
int vfs_mover(const char *origem, const char *dir_destino);
int vfs_renomear(const char *caminho, const char *nome_novo);

#endif
