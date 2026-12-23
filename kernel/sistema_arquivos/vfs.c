/* ==========================================================================
 * ChaOS / Mailos - VFS sobre o MAFS (implementação)
 * ========================================================================== */
#include "vfs.h"
#include "mafs.h"
#include "../memoria/monte.h"
#include "../lib/texto.h"

#define TAMANHO_DISCO (1024 * 1024) /* 1 MiB em memória para esta versão */

static u8 *disco;

static u32 resolver(const char *caminho, int criar, u8 tipo)
{
    u32 atual = mafs_inode_raiz();
    char componente[VFS_MAX_NOME];
    const char *p = caminho;

    while (*p == '/')
        p++;

    while (*p) {
        int n = 0;
        while (*p && *p != '/' && n < VFS_MAX_NOME - 1)
            componente[n++] = *p++;
        componente[n] = 0;
        while (*p == '/')
            p++;
        int ultimo = (*p == 0);

        u32 proximo;
        if (mafs_localizar(atual, componente, &proximo)) {
            atual = proximo;
        } else if (criar && ultimo) {
            atual = mafs_criar(atual, componente, tipo);
            if (!atual)
                return 0;
        } else {
            return 0;
        }
    }
    return atual;
}

static int criar_texto(const char *caminho, const char *texto)
{
    if (!vfs_criar_arquivo(caminho))
        return 0;
    return vfs_escrever(caminho, texto, (u32)texto_tamanho(texto));
}

int vfs_iniciar(void)
{
    disco = alocar(TAMANHO_DISCO);
    if (!disco)
        return 0;
    memoria_preencher(disco, 0, TAMANHO_DISCO);
    if (!mafs_formatar(disco, TAMANHO_DISCO, "CHAOS-ISO"))
        return 0;

    /* Mostra os arquivos reais da ISO + pasta do usuário */
    vfs_criar_diretorio("/usuario");
    vfs_criar_diretorio("/usuario/notas");

    vfs_criar_diretorio("/bibliotecas");
    vfs_criar_diretorio("/aplicativos");

    criar_texto("/chaos-arranque.mailos",
                "ChaOS - imagem de arranque El Torito (estagio 1 + estagio 2).\n");
    criar_texto("/boot.catalog",
                "Catalogo de boot El Torito gerado na criacao da ISO.\n");
    criar_texto("/chaos-nucleo.mailos",
                "Nucleo do ChaOS (kernel).\n");
    criar_texto("/chaos-interface.mailos",
                "Espaco do usuario do ChaOS (interface), carregado pelo bootloader.\n");

    criar_texto("/aplicativos/arquivos.mai",
                "Aplicativo ChaOS: Arquivos (executavel standalone).\n");
    criar_texto("/aplicativos/configuracoes.mai",
                "Aplicativo ChaOS: Configuracoes (executavel standalone).\n");
    criar_texto("/aplicativos/notas.mai",
                "Aplicativo ChaOS: Notas (executavel standalone).\n");
    criar_texto("/aplicativos/monitor.mai",
                "Aplicativo ChaOS: Monitor do Sistema (executavel standalone).\n");

    criar_texto("/bibliotecas/texto.bib",
                "Biblioteca do sistema ChaOS: texto (strings/memoria).\n");
    criar_texto("/bibliotecas/formatar.bib",
                "Biblioteca do sistema ChaOS: formatar (printf sem dependencias).\n");
    criar_texto("/bibliotecas/arquitetura.bib",
                "Biblioteca do sistema ChaOS: arquitetura x86_64 (GDT/IDT/PIC/PIT).\n");
    criar_texto("/bibliotecas/drivers.bib",
                "Biblioteca do sistema ChaOS: drivers (video/teclado/mouse/RTC/serial).\n");
    criar_texto("/bibliotecas/memoria.bib",
                "Biblioteca do sistema ChaOS: memoria (FPM/heap/paginacao).\n");
    criar_texto("/bibliotecas/processos.bib",
                "Biblioteca do sistema ChaOS: processos/escalonamento/troca de contexto.\n");
    criar_texto("/bibliotecas/sistema_arquivos.bib",
                "Biblioteca do sistema ChaOS: MAFS e VFS.\n");
    criar_texto("/bibliotecas/syscall.bib",
                "Biblioteca do sistema ChaOS: chamadas de sistema (int 0x80).\n");

    return 1;
}

int vfs_criar_diretorio(const char *caminho)
{
    return resolver(caminho, 1, MAFS_TIPO_DIRETORIO) != 0;
}

u32 vfs_criar_arquivo(const char *caminho)
{
    return resolver(caminho, 1, MAFS_TIPO_ARQUIVO);
}

int vfs_ler(const char *caminho, void *destino, u32 tamanho)
{
    u32 inode = resolver(caminho, 0, 0);
    if (!inode)
        return 0;
    return mafs_ler_arquivo(inode, destino, tamanho, 0);
}

int vfs_escrever(const char *caminho, const void *dados, u32 tamanho)
{
    u32 inode = resolver(caminho, 0, 0);
    if (!inode)
        return 0;
    return mafs_escrever_arquivo(inode, dados, tamanho, 0);
}

int vfs_listar(const char *caminho, vfs_entrada_t *saida, int maximo)
{
    u32 inode = resolver(caminho, 0, 0);
    if (!inode)
        return 0;

    mafs_info_t temporario[64];
    int quantidade = mafs_listar(inode, temporario, MIN(maximo, 64));
    int escritos = 0;
    for (int i = 0; i < quantidade; i++) {
        if (!texto_comparar(temporario[i].nome, ".") ||
            !texto_comparar(temporario[i].nome, ".."))
            continue;
        texto_copiar_n(saida[escritos].nome, temporario[i].nome, VFS_MAX_NOME - 1);
        saida[escritos].tamanho = temporario[i].tamanho;
        saida[escritos].tipo = temporario[i].tipo;
        escritos++;
    }
    return escritos;
}

int vfs_existe(const char *caminho)
{
    return resolver(caminho, 0, 0) != 0;
}

int vfs_remover(const char *caminho)
{
    char copia[128];
    texto_copiar_n(copia, caminho, sizeof(copia) - 1);
    char *ultima = texto_ultima_barra(copia);
    if (!ultima || ultima == copia) {
        u32 inode = resolver(caminho, 0, 0);
        return inode ? mafs_remover(mafs_inode_raiz(), copia) : 0;
    }
    *ultima = 0;
    u32 diretorio = resolver(copia, 0, 0);
    if (!diretorio)
        return 0;
    return mafs_remover(diretorio, ultima + 1);
}

int vfs_renomear(const char *caminho, const char *nome_novo)
{
    char copia[128];
    texto_copiar_n(copia, caminho, sizeof(copia) - 1);
    char *ultima = texto_ultima_barra(copia);
    if (!ultima)
        return 0;
    char nome[VFS_MAX_NOME];
    texto_copiar_n(nome, ultima + 1, VFS_MAX_NOME - 1);
    if (!nome[0])
        return 0;
    if (ultima == copia) {
        return mafs_renomear(mafs_inode_raiz(), nome, nome_novo);
    }
    *ultima = 0;
    u32 dir = resolver(copia, 0, 0);
    if (!dir)
        return 0;
    return mafs_renomear(dir, nome, nome_novo);
}

int vfs_mover(const char *origem, const char *dir_destino)
{
    /* não mover para dentro de si mesmo */
    tamanho_t lo = texto_tamanho(origem);
    tamanho_t ld = texto_tamanho(dir_destino);
    if (ld >= lo) {
        int igual = 1;
        for (tamanho_t i = 0; i < lo; i++) {
            if (dir_destino[i] != origem[i]) { igual = 0; break; }
        }
        if (igual && (dir_destino[lo] == 0 || dir_destino[lo] == '/'))
            return 0;
    }

    char copia[128];
    texto_copiar_n(copia, origem, sizeof(copia) - 1);
    char *ultima = texto_ultima_barra(copia);
    if (!ultima)
        return 0;
    char nome[VFS_MAX_NOME];
    texto_copiar_n(nome, ultima + 1, VFS_MAX_NOME - 1);
    if (!nome[0])
        return 0;
    if (ultima == copia) {
        u32 dir_d = resolver(dir_destino, 0, 0);
        if (!dir_d)
            return 0;
        return mafs_mover(mafs_inode_raiz(), nome, dir_d);
    }
    *ultima = 0;
    u32 dir_o = resolver(copia, 0, 0);
    u32 dir_d = resolver(dir_destino, 0, 0);
    if (!dir_o || !dir_d)
        return 0;
    return mafs_mover(dir_o, nome, dir_d);
}

