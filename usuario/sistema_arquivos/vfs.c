#include "vfs.h"
#include "../lib/sys.h"

int vfs_criar_diretorio(const char *caminho)
{
    return (int)sys1(SYS_VFS_CRIAR_DIRETORIO, (u64)caminho);
}

u32 vfs_criar_arquivo(const char *caminho)
{
    return (u32)sys1(SYS_VFS_CRIAR_ARQUIVO, (u64)caminho);
}

int vfs_ler(const char *caminho, void *destino, u32 tamanho)
{
    return (int)sys3(SYS_VFS_LER, (u64)caminho, (u64)destino, (u64)tamanho);
}

int vfs_escrever(const char *caminho, const void *dados, u32 tamanho)
{
    return (int)sys3(SYS_VFS_ESCREVER, (u64)caminho, (u64)dados, (u64)tamanho);
}

int vfs_listar(const char *caminho, vfs_entrada_t *saida, int maximo)
{
    return (int)sys3(SYS_VFS_LISTAR, (u64)caminho, (u64)saida, (u64)maximo);
}

int vfs_existe(const char *caminho)
{
    return (int)sys1(SYS_VFS_EXISTE, (u64)caminho);
}

int vfs_remover(const char *caminho)
{
    return (int)sys1(SYS_VFS_REMOVER, (u64)caminho);
}

int vfs_mover(const char *origem, const char *dir_destino)
{
    return (int)sys2(SYS_VFS_MOVER, (u64)origem, (u64)dir_destino);
}

int vfs_renomear(const char *caminho, const char *nome_novo)
{
    return (int)sys2(SYS_VFS_RENOMEAR, (u64)caminho, (u64)nome_novo);
}
