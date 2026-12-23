/* ==========================================================================
 * ChaOS / Mailos - MAFS (implementação)
 * ========================================================================== */
#include "mafs.h"
#include "../lib/texto.h"

typedef struct {
    u8 *disco;
    u32 total_blocos;
    mafs_superbloco_t sb;
    int montado;
} mafs_t;

static mafs_t sistema;

/* --------------------------------------------------------------------------
 * Blocos
 * -------------------------------------------------------------------------- */
static int ler_bloco(u32 numero, void *destino)
{
    if (!sistema.montado || numero >= sistema.total_blocos)
        return 0;
    memoria_copiar(destino, sistema.disco + (tamanho_t)numero * MAFS_TAMANHO_BLOCO,
                   MAFS_TAMANHO_BLOCO);
    return 1;
}

static int gravar_bloco(u32 numero, const void *origem)
{
    if (!sistema.montado || numero >= sistema.total_blocos)
        return 0;
    memoria_copiar(sistema.disco + (tamanho_t)numero * MAFS_TAMANHO_BLOCO, origem,
                   MAFS_TAMANHO_BLOCO);
    return 1;
}

static void gravar_superbloco(void)
{
    u8 buffer[MAFS_TAMANHO_BLOCO];
    memoria_preencher(buffer, 0, sizeof(buffer));
    memoria_copiar(buffer, &sistema.sb, sizeof(sistema.sb));
    gravar_bloco(0, buffer);
}

/* --------------------------------------------------------------------------
 * Bitmaps
 * -------------------------------------------------------------------------- */
static int bit_teste(u32 bloco_bitmap, u32 indice)
{
    u8 buffer[MAFS_TAMANHO_BLOCO];
    if (!ler_bloco(bloco_bitmap, buffer))
        return 0;
    return buffer[indice / 8] & (1u << (indice % 8));
}

static void bit_definir(u32 bloco_bitmap, u32 indice, int valor)
{
    u8 buffer[MAFS_TAMANHO_BLOCO];
    if (!ler_bloco(bloco_bitmap, buffer))
        return;
    if (valor)
        buffer[indice / 8] |= (u8)(1u << (indice % 8));
    else
        buffer[indice / 8] &= (u8)~(1u << (indice % 8));
    gravar_bloco(bloco_bitmap, buffer);
}

static u32 alocar_bloco(void)
{
    for (u32 b = 0; b < sistema.total_blocos; b++) {
        if (!bit_teste(sistema.sb.bloco_bitmap_blocos, b)) {
            bit_definir(sistema.sb.bloco_bitmap_blocos, b, 1);
            u8 zeros[MAFS_TAMANHO_BLOCO];
            memoria_preencher(zeros, 0, sizeof(zeros));
            gravar_bloco(b, zeros);
            sistema.sb.blocos_livres--;
            gravar_superbloco();
            return b;
        }
    }
    return 0;
}

static void liberar_bloco(u32 bloco)
{
    if (!bloco)
        return;
    bit_definir(sistema.sb.bloco_bitmap_blocos, bloco, 0);
    sistema.sb.blocos_livres++;
    gravar_superbloco();
}

static u32 alocar_inode(void)
{
    for (u32 i = 1; i < sistema.sb.total_inodes; i++) {
        if (!bit_teste(sistema.sb.bloco_bitmap_inodes, i)) {
            bit_definir(sistema.sb.bloco_bitmap_inodes, i, 1);
            sistema.sb.inodes_livres--;
            gravar_superbloco();
            return i;
        }
    }
    return 0;
}

static void liberar_inode(u32 numero)
{
    bit_definir(sistema.sb.bloco_bitmap_inodes, numero, 0);
    sistema.sb.inodes_livres++;
    gravar_superbloco();
}

/* --------------------------------------------------------------------------
 * Inodes
 * -------------------------------------------------------------------------- */
int mafs_ler_inode(u32 numero, mafs_inode_t *saida)
{
    if (!sistema.montado || numero >= sistema.sb.total_inodes)
        return 0;
    u32 por_bloco = MAFS_TAMANHO_BLOCO / sizeof(mafs_inode_t);
    u8 buffer[MAFS_TAMANHO_BLOCO];
    if (!ler_bloco(sistema.sb.bloco_tabela_inodes + numero / por_bloco, buffer))
        return 0;
    memoria_copiar(saida, buffer + (numero % por_bloco) * sizeof(mafs_inode_t),
                   sizeof(mafs_inode_t));
    return 1;
}

static int gravar_inode(u32 numero, const mafs_inode_t *inode)
{
    if (numero >= sistema.sb.total_inodes)
        return 0;
    u32 por_bloco = MAFS_TAMANHO_BLOCO / sizeof(mafs_inode_t);
    u8 buffer[MAFS_TAMANHO_BLOCO];
    if (!ler_bloco(sistema.sb.bloco_tabela_inodes + numero / por_bloco, buffer))
        return 0;
    memoria_copiar(buffer + (numero % por_bloco) * sizeof(mafs_inode_t), inode,
                   sizeof(mafs_inode_t));
    return gravar_bloco(sistema.sb.bloco_tabela_inodes + numero / por_bloco, buffer);
}

/* --------------------------------------------------------------------------
 * Mapeamento de blocos de um arquivo
 * -------------------------------------------------------------------------- */
static u32 mapear(mafs_inode_t *inode, u32 logico, int criar, int *alterou)
{
    if (logico < MAFS_BLOCOS_DIRETOS) {
        if (!inode->blocos[logico] && criar) {
            inode->blocos[logico] = alocar_bloco();
            *alterou = 1;
        }
        return inode->blocos[logico];
    }

    u32 indice = logico - MAFS_BLOCOS_DIRETOS;
    u32 por_bloco = MAFS_TAMANHO_BLOCO / sizeof(u32);
    if (indice >= por_bloco)
        return 0;

    if (!inode->bloco_indireto && criar) {
        inode->bloco_indireto = alocar_bloco();
        if (inode->bloco_indireto) {
            u8 zeros[MAFS_TAMANHO_BLOCO];
            memoria_preencher(zeros, 0, sizeof(zeros));
            gravar_bloco(inode->bloco_indireto, zeros);
            *alterou = 1;
        }
    }
    if (!inode->bloco_indireto)
        return 0;

    u32 ponteiros[MAFS_TAMANHO_BLOCO / sizeof(u32)];
    ler_bloco(inode->bloco_indireto, ponteiros);
    if (!ponteiros[indice] && criar) {
        ponteiros[indice] = alocar_bloco();
        gravar_bloco(inode->bloco_indireto, ponteiros);
        *alterou = 1;
    }
    return ponteiros[indice];
}

int mafs_ler_arquivo(u32 numero, void *destino, u32 tamanho, u32 deslocamento)
{
    mafs_inode_t inode;
    if (!mafs_ler_inode(numero, &inode) || inode.tipo == MAFS_TIPO_LIVRE)
        return 0;
    if (deslocamento >= inode.tamanho)
        return 0;
    if (deslocamento + tamanho > inode.tamanho)
        tamanho = inode.tamanho - deslocamento;

    u8 *saida = destino;
    u32 lidos = 0;
    while (lidos < tamanho) {
        u32 posicao = deslocamento + lidos;
        u32 logico = posicao / MAFS_TAMANHO_BLOCO;
        u32 dentro = posicao % MAFS_TAMANHO_BLOCO;
        u32 quanto = MIN(tamanho - lidos, MAFS_TAMANHO_BLOCO - dentro);
        int alterou = 0;
        u32 bloco = mapear(&inode, logico, 0, &alterou);
        if (!bloco)
            break;
        u8 buffer[MAFS_TAMANHO_BLOCO];
        ler_bloco(bloco, buffer);
        memoria_copiar(saida + lidos, buffer + dentro, quanto);
        lidos += quanto;
    }
    return (int)lidos;
}

int mafs_escrever_arquivo(u32 numero, const void *dados, u32 tamanho, u32 deslocamento)
{
    mafs_inode_t inode;
    if (!mafs_ler_inode(numero, &inode) || inode.tipo == MAFS_TIPO_LIVRE)
        return 0;

    const u8 *origem = dados;
    u32 escritos = 0;
    int alterou = 0;
    while (escritos < tamanho) {
        u32 posicao = deslocamento + escritos;
        u32 logico = posicao / MAFS_TAMANHO_BLOCO;
        u32 dentro = posicao % MAFS_TAMANHO_BLOCO;
        u32 quanto = MIN(tamanho - escritos, MAFS_TAMANHO_BLOCO - dentro);
        u32 bloco = mapear(&inode, logico, 1, &alterou);
        if (!bloco)
            break;
        u8 buffer[MAFS_TAMANHO_BLOCO];
        ler_bloco(bloco, buffer);
        memoria_copiar(buffer + dentro, origem + escritos, quanto);
        gravar_bloco(bloco, buffer);
        escritos += quanto;
    }
    if (deslocamento + escritos > inode.tamanho)
        inode.tamanho = deslocamento + escritos;
    inode.modificado = 1;
    gravar_inode(numero, &inode);
    return (int)escritos;
}

/* --------------------------------------------------------------------------
 * Diretórios
 * -------------------------------------------------------------------------- */
int mafs_localizar(u32 diretorio, const char *nome, u32 *inode)
{
    mafs_inode_t dir;
    if (!mafs_ler_inode(diretorio, &dir) || dir.tipo != MAFS_TIPO_DIRETORIO)
        return 0;
    u32 total = dir.tamanho / sizeof(mafs_entrada_t);
    for (u32 i = 0; i < total; i++) {
        mafs_entrada_t entrada;
        if (mafs_ler_arquivo(diretorio, &entrada, sizeof(entrada),
                             i * sizeof(mafs_entrada_t)) != (int)sizeof(entrada))
            break;
        if (entrada.inode && !texto_comparar(entrada.nome, nome)) {
            if (inode)
                *inode = entrada.inode;
            return 1;
        }
    }
    return 0;
}

u32 mafs_criar(u32 diretorio, const char *nome, u8 tipo)
{
    mafs_inode_t dir;
    if (!mafs_ler_inode(diretorio, &dir) || dir.tipo != MAFS_TIPO_DIRETORIO)
        return 0;
    u32 existente;
    if (mafs_localizar(diretorio, nome, &existente))
        return existente;

    u32 numero = alocar_inode();
    if (!numero)
        return 0;

    mafs_inode_t inode;
    memoria_preencher(&inode, 0, sizeof(inode));
    inode.usado = 1;
    inode.tipo = tipo;
    inode.permissoes = 0xFF;
    gravar_inode(numero, &inode);

    mafs_entrada_t entrada;
    memoria_preencher(&entrada, 0, sizeof(entrada));
    entrada.inode = numero;
    texto_copiar_n(entrada.nome, nome, MAFS_MAX_NOME);

    /* procura um espaço livre na lista de entradas, senão anexa */
    u32 posicao = dir.tamanho;
    u32 total = dir.tamanho / sizeof(mafs_entrada_t);
    for (u32 i = 0; i < total; i++) {
        mafs_entrada_t existente_entrada;
        mafs_ler_arquivo(diretorio, &existente_entrada, sizeof(existente_entrada),
                         i * sizeof(mafs_entrada_t));
        if (!existente_entrada.inode) {
            posicao = i * sizeof(mafs_entrada_t);
            break;
        }
    }
    mafs_escrever_arquivo(diretorio, &entrada, sizeof(entrada), posicao);
    return numero;
}

int mafs_listar(u32 diretorio, mafs_info_t *saida, int maximo)
{
    mafs_inode_t dir;
    if (!mafs_ler_inode(diretorio, &dir) || dir.tipo != MAFS_TIPO_DIRETORIO)
        return 0;
    int quantidade = 0;
    u32 total = dir.tamanho / sizeof(mafs_entrada_t);
    for (u32 i = 0; i < total && quantidade < maximo; i++) {
        mafs_entrada_t entrada;
        if (mafs_ler_arquivo(diretorio, &entrada, sizeof(entrada),
                             i * sizeof(mafs_entrada_t)) != (int)sizeof(entrada))
            break;
        if (!entrada.inode)
            continue;
        mafs_inode_t inode;
        if (!mafs_ler_inode(entrada.inode, &inode))
            continue;
        texto_copiar_n(saida[quantidade].nome, entrada.nome, 27);
        saida[quantidade].inode = entrada.inode;
        saida[quantidade].tamanho = inode.tamanho;
        saida[quantidade].tipo = inode.tipo;
        quantidade++;
    }
    return quantidade;
}

int mafs_remover(u32 diretorio, const char *nome)
{
    mafs_inode_t dir;
    if (!mafs_ler_inode(diretorio, &dir))
        return 0;
    u32 total = dir.tamanho / sizeof(mafs_entrada_t);
    for (u32 i = 0; i < total; i++) {
        mafs_entrada_t entrada;
        if (mafs_ler_arquivo(diretorio, &entrada, sizeof(entrada),
                             i * sizeof(mafs_entrada_t)) != (int)sizeof(entrada))
            break;
        if (!entrada.inode || texto_comparar(entrada.nome, nome))
            continue;

        mafs_inode_t inode;
        if (mafs_ler_inode(entrada.inode, &inode)) {
            for (int b = 0; b < MAFS_BLOCOS_DIRETOS; b++)
                liberar_bloco(inode.blocos[b]);
            if (inode.bloco_indireto) {
                u32 ponteiros[MAFS_TAMANHO_BLOCO / sizeof(u32)];
                ler_bloco(inode.bloco_indireto, ponteiros);
                for (u32 p = 0; p < MAFS_TAMANHO_BLOCO / sizeof(u32); p++)
                    if (ponteiros[p])
                        liberar_bloco(ponteiros[p]);
                liberar_bloco(inode.bloco_indireto);
            }
        }
        liberar_inode(entrada.inode);

        mafs_entrada_t vazio;
        memoria_preencher(&vazio, 0, sizeof(vazio));
        mafs_escrever_arquivo(diretorio, &vazio, sizeof(vazio), i * sizeof(mafs_entrada_t));
        return 1;
    }
    return 0;
}

int mafs_renomear(u32 diretorio, const char *nome, const char *nome_novo)
{
    if (!nome || !nome[0] || !nome_novo || !nome_novo[0])
        return 0;
    mafs_inode_t dir;
    if (!mafs_ler_inode(diretorio, &dir) || dir.tipo != MAFS_TIPO_DIRETORIO)
        return 0;
    u32 existente;
    if (mafs_localizar(diretorio, nome_novo, &existente))
        return 0;
    u32 total = dir.tamanho / sizeof(mafs_entrada_t);
    for (u32 i = 0; i < total; i++) {
        mafs_entrada_t entrada;
        if (mafs_ler_arquivo(diretorio, &entrada, sizeof(entrada),
                             i * sizeof(mafs_entrada_t)) != (int)sizeof(entrada))
            break;
        if (!entrada.inode || texto_comparar(entrada.nome, nome))
            continue;
        memoria_preencher(entrada.nome, 0, sizeof(entrada.nome));
        texto_copiar_n(entrada.nome, nome_novo, sizeof(entrada.nome) - 1);
        mafs_escrever_arquivo(diretorio, &entrada, sizeof(entrada), i * sizeof(mafs_entrada_t));
        return 1;
    }
    return 0;
}

int mafs_mover(u32 dir_origem, const char *nome, u32 dir_destino)
{
    if (!nome || !nome[0])
        return 0;
    mafs_inode_t dir_o;
    mafs_inode_t dir_d;
    if (!mafs_ler_inode(dir_origem, &dir_o) || dir_o.tipo != MAFS_TIPO_DIRETORIO)
        return 0;
    if (!mafs_ler_inode(dir_destino, &dir_d) || dir_d.tipo != MAFS_TIPO_DIRETORIO)
        return 0;

    /* destino já tem item com mesmo nome */
    u32 existente;
    if (mafs_localizar(dir_destino, nome, &existente))
        return 0;

    u32 total = dir_o.tamanho / sizeof(mafs_entrada_t);
    for (u32 i = 0; i < total; i++) {
        mafs_entrada_t entrada;
        if (mafs_ler_arquivo(dir_origem, &entrada, sizeof(entrada),
                             i * sizeof(mafs_entrada_t)) != (int)sizeof(entrada))
            break;
        if (!entrada.inode || texto_comparar(entrada.nome, nome))
            continue;

        /* não mover diretório para dentro dele mesmo */
        if (entrada.inode == dir_destino)
            return 0;

        /* adiciona no destino */
        mafs_inode_t dir_d2;
        if (!mafs_ler_inode(dir_destino, &dir_d2))
            return 0;
        u32 total_d = dir_d2.tamanho / sizeof(mafs_entrada_t);
        u32 posicao = total_d * sizeof(mafs_entrada_t);
        for (u32 j = 0; j < total_d; j++) {
            mafs_entrada_t e2;
            mafs_ler_arquivo(dir_destino, &e2, sizeof(e2), j * sizeof(mafs_entrada_t));
            if (!e2.inode) {
                posicao = j * sizeof(mafs_entrada_t);
                break;
            }
        }
        mafs_escrever_arquivo(dir_destino, &entrada, sizeof(entrada), posicao);

        /* remove da origem sem liberar inode/blocos */
        mafs_entrada_t vazio;
        memoria_preencher(&vazio, 0, sizeof(vazio));
        mafs_escrever_arquivo(dir_origem, &vazio, sizeof(vazio), i * sizeof(mafs_entrada_t));
        return 1;
    }
    return 0;
}

/* --------------------------------------------------------------------------
 * Formatação e montagem
 * -------------------------------------------------------------------------- */
int mafs_formatar(u8 *disco, u32 tamanho_bytes, const char *rotulo)
{
    (void)rotulo;
    u32 total_blocos = tamanho_bytes / MAFS_TAMANHO_BLOCO;
    if (total_blocos < 32)
        return 0;

    u32 total_inodes = total_blocos / 8;
    if (total_inodes > 128)
        total_inodes = 128;
    if (total_inodes < 16)
        total_inodes = 16;

    u32 blocos_tabela = (total_inodes * sizeof(mafs_inode_t) + MAFS_TAMANHO_BLOCO - 1) /
                        MAFS_TAMANHO_BLOCO;

    sistema.disco = disco;
    sistema.total_blocos = total_blocos;
    memoria_preencher(&sistema.sb, 0, sizeof(sistema.sb));
    sistema.sb.magia = MAFS_MAGIA;
    sistema.sb.versao = MAFS_VERSAO;
    sistema.sb.tamanho_bloco = MAFS_TAMANHO_BLOCO;
    sistema.sb.total_blocos = total_blocos;
    sistema.sb.total_inodes = total_inodes;
    sistema.sb.bloco_bitmap_blocos = 1;
    sistema.sb.bloco_bitmap_inodes = 2;
    sistema.sb.bloco_tabela_inodes = 3;
    sistema.sb.inode_raiz = 1;
    sistema.montado = 1;

    /* limpa bitmaps e tabela */
    u8 zeros[MAFS_TAMANHO_BLOCO];
    memoria_preencher(zeros, 0, sizeof(zeros));
    gravar_bloco(1, zeros);
    gravar_bloco(2, zeros);
    for (u32 b = 0; b < blocos_tabela; b++)
        gravar_bloco(3 + b, zeros);

    u32 primeiro_dado = 3 + blocos_tabela;
    sistema.sb.blocos_livres = total_blocos;
    sistema.sb.inodes_livres = total_inodes;

    /* marca os blocos de metadados como ocupados */
    for (u32 b = 0; b < primeiro_dado; b++) {
        bit_definir(1, b, 1);
        sistema.sb.blocos_livres--;
    }

    /* inode raiz = diretório vazio (inode 1; o 0 fica reservado) */
    mafs_inode_t raiz;
    memoria_preencher(&raiz, 0, sizeof(raiz));
    raiz.usado = 1;
    raiz.tipo = MAFS_TIPO_DIRETORIO;
    raiz.permissoes = 0xFF;
    gravar_inode(1, &raiz);
    bit_definir(2, 0, 1);
    bit_definir(2, 1, 1);
    sistema.sb.inodes_livres -= 2;

    gravar_superbloco();

    /* entradas "." e ".." */
    mafs_entrada_t ponto;
    memoria_preencher(&ponto, 0, sizeof(ponto));
    ponto.inode = 1;
    texto_copiar(ponto.nome, ".");
    mafs_escrever_arquivo(1, &ponto, sizeof(ponto), 0);
    texto_copiar(ponto.nome, "..");
    mafs_escrever_arquivo(1, &ponto, sizeof(ponto), sizeof(ponto));

    return 1;
}

int mafs_montar(u8 *disco, u32 tamanho_bytes)
{
    sistema.disco = disco;
    sistema.total_blocos = tamanho_bytes / MAFS_TAMANHO_BLOCO;

    u8 buffer[MAFS_TAMANHO_BLOCO];
    sistema.montado = 1;
    if (!ler_bloco(0, buffer))
        return 0;
    memoria_copiar(&sistema.sb, buffer, sizeof(sistema.sb));

    if (sistema.sb.magia != MAFS_MAGIA || sistema.sb.versao != MAFS_VERSAO ||
        sistema.sb.tamanho_bloco != MAFS_TAMANHO_BLOCO || !sistema.sb.total_inodes)
        return 0;
    return 1;
}

u32 mafs_inode_raiz(void)
{
    return sistema.sb.inode_raiz;
}

