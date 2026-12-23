/* ==========================================================================
 * ChaOS / Mailos - Aplicativo Arquivos (explorador do MAFS)
 * ========================================================================== */
#include "../ui.h"
#include "../apps/apps.h"
#include "../icone.h"
#include "../../memoria/monte.h"
#include "../../sistema_arquivos/vfs.h"
#include "../../arquitetura/temporizador.h"
#include "../../lib/texto.h"
#include "../../lib/formatar.h"

#define MAX_ENTRADAS 32

static int arquivos_versao = 0;

void arquivos_marcar_sujo(void)
{
    arquivos_versao++;
}

typedef struct {
    char caminho[128];
    vfs_entrada_t entradas[MAX_ENTRADAS];
    int quantidade;
    int selecionado;
    char previa[1500];
    int tamanho_previa;
    u64 ultimo_clique;
    int ultima_linha;
    int modo_salvar;
    int modo_mover;
    int renomeando;
    char nome_novo[32];
    int nome_novo_tam;
    int versao_vista;
} estado_arquivos_t;

static void juntar_caminho(const char *base, const char *nome, char *saida, tamanho_t maximo)
{
    if (!texto_comparar(base, "/"))
        formatar(saida, maximo, "/%s", nome);
    else
        formatar(saida, maximo, "%s/%s", base, nome);
}

static void arquivos_atualizar(estado_arquivos_t *e)
{
    e->quantidade = vfs_listar(e->caminho, e->entradas, MAX_ENTRADAS);
    if (e->modo_mover) {
        const char *origem = ui_caminho_movendo();
        if (origem && origem[0]) {
            /* nome da origem */
            const char *nome_origem = origem;
            for (const char *p = origem; *p; p++)
                if (*p == '/')
                    nome_origem = p + 1;
            /* diretório da origem */
            char dir_origem[128];
            texto_copiar_n(dir_origem, origem, sizeof(dir_origem) - 1);
            char *ultima = texto_ultima_barra(dir_origem);
            if (ultima == dir_origem)
                dir_origem[1] = 0;
            else if (ultima)
                *ultima = 0;
            /* esconde o item sendo movido e a pasta notas no seletor de mover */
            int w = 0;
            for (int i = 0; i < e->quantidade; i++) {
                if (texto_comparar(dir_origem, e->caminho) == 0 &&
                    texto_comparar(e->entradas[i].nome, nome_origem) == 0)
                    continue;
                if (e->entradas[i].tipo == 2 && texto_comparar(e->entradas[i].nome, "notas") == 0)
                    continue;
                if (w != i)
                    e->entradas[w] = e->entradas[i];
                w++;
            }
            e->quantidade = w;
        }
    }
    e->selecionado = -1;
    e->tamanho_previa = 0;
    e->previa[0] = 0;
}

static void arquivos_iniciar(janela_t *j)
{
    estado_arquivos_t *e = alocar_zero(sizeof(*e));
    j->estado = e;
    e->modo_salvar = 0;
    e->modo_mover = 0;
    e->versao_vista = arquivos_versao;
    texto_copiar(e->caminho, "/usuario");
    if (j->argumento[0] == 's' && j->argumento[1] == 'a' && j->argumento[2] == 'l' &&
        j->argumento[3] == 'v' && j->argumento[4] == 'a' && j->argumento[5] == 'r' &&
        j->argumento[6] == ':') {
        e->modo_salvar = 1;
        texto_copiar_n(e->caminho, j->argumento + 7, sizeof(e->caminho) - 1);
    } else if (j->argumento[0] == 'm' && j->argumento[1] == 'o' && j->argumento[2] == 'v' &&
               j->argumento[3] == 'e' && j->argumento[4] == 'r' && j->argumento[5] == ':') {
        e->modo_mover = 1;
        texto_copiar_n(e->caminho, j->argumento + 6, sizeof(e->caminho) - 1);
    } else if (j->argumento[0]) {
        texto_copiar_n(e->caminho, j->argumento, sizeof(e->caminho) - 1);
    }
    arquivos_atualizar(e);
}

static void abrir_selecionado(estado_arquivos_t *e)
{
    if (e->selecionado < 0 || e->selecionado >= e->quantidade)
        return;
    vfs_entrada_t *entrada = &e->entradas[e->selecionado];
    char caminho[128];
    juntar_caminho(e->caminho, entrada->nome, caminho, sizeof(caminho));
    if (entrada->tipo == 2) {
        texto_copiar_n(e->caminho, caminho, sizeof(e->caminho) - 1);
        arquivos_atualizar(e);
    } else {
        janela_criar_com_argumento(&app_notas, caminho);
    }
}

static int dentro_de_usuario(const char *caminho)
{
    if (texto_comparar(caminho, "/usuario") == 0)
        return 1;
    /* começa com "/usuario/" */
    const char *prefixo = "/usuario/";
    for (int i = 0; prefixo[i]; i++) {
        if (caminho[i] != prefixo[i])
            return 0;
    }
    return 1;
}

static void subir_diretorio(estado_arquivos_t *e)
{
    if (!texto_comparar(e->caminho, "/"))
        return;
    int n = (int)texto_tamanho(e->caminho);
    while (n > 0 && e->caminho[n - 1] != '/')
        n--;
    if (n > 0)
        n--;
    e->caminho[n] = 0;
    if (!e->caminho[0])
        texto_copiar(e->caminho, "/");
    arquivos_atualizar(e);
}

static void arquivos_desenhar(janela_t *j, superficie_t *s, int x, int y, int largura, int altura)
{
    estado_arquivos_t *e = j->estado;
    tema_t *t = tema_atual();

    if (e->versao_vista != arquivos_versao) {
        arquivos_atualizar(e);
        e->versao_vista = arquivos_versao;
    }

    desenhar_retangulo(s, x, y, largura, altura, t->fundo_secundario);
    desenhar_retangulo(s, x, y, largura, 40, t->superficie_alta);
    desenhar_retangulo(s, x, y + 40, largura, 1, t->borda);

    if (e->modo_salvar) {
        widget_botao(s, x + 10, y + 8, 70, 24, "Voltar", 0, 0);
        widget_botao(s, x + 90, y + 8, 90, 24, "Salvar aqui", 0, 0);
        desenhar_texto(s, x + 200, y + 16, e->caminho, t->texto, 1);
    } else if (e->modo_mover) {
        widget_botao(s, x + 10, y + 8, 70, 24, "Voltar", 0, 0);
        widget_botao(s, x + 90, y + 8, 90, 24, "Mover aqui", 0, 0);
        desenhar_texto(s, x + 200, y + 16, e->caminho, t->texto, 1);
    } else {
        if (texto_comparar(e->caminho, "/") != 0) {
            widget_botao(s, x + 10, y + 8, 70, 24, "Voltar", 0, 0);
            desenhar_texto(s, x + 90, y + 16, e->caminho, t->texto, 1);
        } else {
            desenhar_texto(s, x + 16, y + 16, e->caminho, t->texto, 1);
        }
        int tem_selecao = (e->selecionado >= 0 && e->selecionado < e->quantidade);
        int notas_protegida = 0;
        if (tem_selecao) {
            vfs_entrada_t *sel = &e->entradas[e->selecionado];
            if (sel->tipo == 2 && texto_comparar(sel->nome, "notas") == 0 &&
                texto_comparar(e->caminho, "/usuario") == 0)
                notas_protegida = 1;
        }
        if (dentro_de_usuario(e->caminho) && tem_selecao && !notas_protegida)
            widget_botao(s, x + largura - 490, y + 8, 80, 24, "Renomear", 0, 0);
        if (dentro_de_usuario(e->caminho) && tem_selecao && !notas_protegida)
            widget_botao(s, x + largura - 400, y + 8, 80, 24, "Mover", 0, 0);
        if (dentro_de_usuario(e->caminho))
            widget_botao(s, x + largura - 310, y + 8, 90, 24, "Nova pasta", 0, 0);
        if (dentro_de_usuario(e->caminho) && tem_selecao && !notas_protegida)
            widget_botao(s, x + largura - 210, y + 8, 80, 24, "Excluir", 0, 0);
        if (texto_comparar(e->caminho, "/usuario/notas") == 0)
            widget_botao(s, x + largura - 120, y + 8, 100, 24, "Criar nota", 0, 0);

        if (e->renomeando) {
            desenhar_retangulo_arredondado(s, x + 10, y + 44, largura - 20, 28, 4, t->fundo);
            desenhar_contorno_arredondado(s, x + 10, y + 44, largura - 20, 28, 4, t->destaque);
            desenhar_texto(s, x + 18, y + 54, "Nome:", t->texto_suave, 1);
            desenhar_texto(s, x + 60, y + 54, e->nome_novo, t->texto, 1);
            desenhar_texto(s, x + largura - 180, y + 54, "Enter=ok  Esc=cancela", t->texto_suave, 1);
        }
    }

    int desloc = e->renomeando ? 34 : 0;
    if (!e->quantidade)
        desenhar_texto(s, x + 20, y + 64 + desloc, "Pasta vazia.", t->texto_suave, 1);

    for (int i = 0; i < e->quantidade; i++) {
        int ry = y + 48 + desloc + i * 26;
        if (ry + 26 > y + altura)
            break;
        int selecionada = i == e->selecionado;
        if (selecionada)
            desenhar_retangulo_arredondado(s, x + 8, ry, largura * 6 / 10 - 16, 24, 6, t->superficie_alta);
        desenhar_icone(s, x + 14, ry + 4, 16,
                       e->entradas[i].tipo == 2 ? ICONE_PASTA : ICONE_DOCUMENTO, t->destaque);
        desenhar_texto(s, x + 38, ry + 8, e->entradas[i].nome, t->texto, 1);
        char tamanho[32];
        if (e->entradas[i].tipo == 2)
            texto_copiar(tamanho, "<pasta>");
        else
            formatar(tamanho, sizeof(tamanho), "%lu B", (unsigned long)e->entradas[i].tamanho);
        desenhar_texto(s, x + largura * 6 / 10 - medir_texto(tamanho, 1) - 16, ry + 8, tamanho,
                       t->texto_suave, 1);
    }

    /* painel de visualização */
    int px = x + largura * 6 / 10 + 8;
    int pl = largura - (px - x) - 16;
    desenhar_retangulo_arredondado(s, px, y + 48 + desloc, pl, altura - 64 - desloc, 8, t->fundo);
    desenhar_contorno_arredondado(s, px, y + 48 + desloc, pl, altura - 64 - desloc, 8, t->borda);

    if (e->selecionado < 0) {
        desenhar_texto(s, px + 12, y + 60 + desloc, "Selecione um item para visualizar.", t->texto_suave, 1);
    } else if (e->entradas[e->selecionado].tipo == 2) {
        desenhar_texto(s, px + 12, y + 60 + desloc, "Pasta.", t->texto_suave, 1);
    } else {
        int py = y + 58 + desloc;
        int linha = 0;
        int max_colunas = (pl - 24) / 6;
        if (max_colunas < 8)
            max_colunas = 8;
        char linha_texto[80];
        int n = 0;
        for (int i = 0; i <= e->tamanho_previa && linha < 24; i++) {
            int fim = (i == e->tamanho_previa) || e->previa[i] == '\n';
            if (fim || n >= max_colunas) {
                linha_texto[n] = 0;
                desenhar_texto(s, px + 12, py, linha_texto, t->texto, 1);
                py += 12;
                linha++;
                n = 0;
                if (i == e->tamanho_previa)
                    break;
                if (e->previa[i] == '\n')
                    continue;
            }
            if (n < (int)sizeof(linha_texto) - 1)
                linha_texto[n++] = e->previa[i];
        }
    }
}

static void arquivos_evento(janela_t *j, evento_ui_t *ev)
{
    estado_arquivos_t *e = j->estado;

    /* renomeação: captura teclado */
    if (e->renomeando && ev->tipo == EVENTO_TECLA) {
        u32 c = ev->tecla.codigo;
        if (c == TECLA_ESCAPE) {
            e->renomeando = 0;
        } else if (c == TECLA_ENTER) {
            if (e->nome_novo_tam > 0 && e->selecionado >= 0 && e->selecionado < e->quantidade) {
                char caminho[128];
                juntar_caminho(e->caminho, e->entradas[e->selecionado].nome, caminho, sizeof(caminho));
                if (vfs_renomear(caminho, e->nome_novo)) {
                    notificar("Arquivos", "Item renomeado.");
                    arquivos_atualizar(e);
                    arquivos_marcar_sujo();
                } else {
                    notificar("Arquivos", "Não foi possível renomear.");
                }
            }
            e->renomeando = 0;
        } else if (c == TECLA_BACKSPACE) {
            if (e->nome_novo_tam > 0)
                e->nome_novo[--e->nome_novo_tam] = 0;
        } else if (c >= 32 && c < 127 && e->nome_novo_tam < (int)sizeof(e->nome_novo) - 1) {
            e->nome_novo[e->nome_novo_tam++] = (char)c;
            e->nome_novo[e->nome_novo_tam] = 0;
        }
        ui_marcar_redesenho();
        return;
    }

    if (ev->tipo != EVENTO_MOUSE_BOTAO || !ev->pressionado)
        return;

    int x = ev->x;
    int y = ev->y;

    if (e->renomeando) {
        e->renomeando = 0;
        ui_marcar_redesenho();
        return;
    }

    if (e->modo_salvar && y >= 8 && y < 32) {
        /* Voltar (limitado a /usuario) */
        if (x >= 10 && x < 80) {
            if (texto_comparar(e->caminho, "/usuario") != 0)
                subir_diretorio(e);
            ui_marcar_redesenho();
            return;
        }
        /* Salvar aqui */
        if (x >= 90 && x < 180) {
            if (dentro_de_usuario(e->caminho)) {
                janela_t *origem = ui_janela_salvando();
                if (origem)
                    notas_salvar_no_diretorio(origem, e->caminho);
                ui_limpar_seletor_salvar();
                janela_fechar(j);
                notificar("Notas", "Nota salva.");
            } else {
                notificar("Notas", "Escolha uma pasta dentro de /usuario.");
            }
            ui_marcar_redesenho();
            return;
        }
    }

    if (e->modo_mover && y >= 8 && y < 32) {
        /* Voltar (limitado a /usuario) */
        if (x >= 10 && x < 80) {
            if (texto_comparar(e->caminho, "/usuario") != 0)
                subir_diretorio(e);
            ui_marcar_redesenho();
            return;
        }
        /* Mover aqui */
        if (x >= 90 && x < 180) {
            if (dentro_de_usuario(e->caminho)) {
                const char *origem = ui_caminho_movendo();
                if (origem && origem[0] && vfs_mover(origem, e->caminho)) {
                    notificar("Arquivos", "Item movido.");
                    arquivos_marcar_sujo();
                } else {
                    notificar("Arquivos", "Não foi possível mover.");
                }
                ui_limpar_seletor_mover();
                janela_fechar(j);
            } else {
                notificar("Arquivos", "Escolha uma pasta dentro de /usuario.");
            }
            ui_marcar_redesenho();
            return;
        }
    }

    /* botão "Criar nota" dentro de /usuario/notas */
    if (!e->modo_salvar && !e->modo_mover && texto_comparar(e->caminho, "/usuario/notas") == 0 &&
        y >= 8 && y < 32) {
        int largura = j->largura - JANELA_MARGEM_CONTEUDO * 2;
        if (x >= largura - 120 && x < largura - 20) {
            char caminho[128];
            int n = 1;
            do {
                formatar(caminho, sizeof(caminho), "%s/nota-%d.txt", e->caminho, n++);
            } while (vfs_existe(caminho) && n < 100);
            vfs_criar_arquivo(caminho);
            arquivos_atualizar(e);
            ui_marcar_redesenho();
            return;
        }
    }

    /* Voltar (modo normal, não na raiz) */
    if (!e->modo_salvar && !e->modo_mover && texto_comparar(e->caminho, "/") != 0 &&
        y >= 8 && y < 32) {
        if (x >= 10 && x < 80) {
            subir_diretorio(e);
            ui_marcar_redesenho();
            return;
        }
    }

    /* Renomear (a partir de /usuario; "notas" protegida) */
    if (!e->modo_salvar && !e->modo_mover && !e->renomeando && dentro_de_usuario(e->caminho) &&
        e->selecionado >= 0 && e->selecionado < e->quantidade && y >= 8 && y < 32) {
        int largura = j->largura - JANELA_MARGEM_CONTEUDO * 2;
        if (x >= largura - 490 && x < largura - 410) {
            vfs_entrada_t *entrada = &e->entradas[e->selecionado];
            if (entrada->tipo == 2 && texto_comparar(entrada->nome, "notas") == 0 &&
                texto_comparar(e->caminho, "/usuario") == 0) {
                /* notas protegida: sem ação */
            } else {
                texto_copiar_n(e->nome_novo, entrada->nome, sizeof(e->nome_novo) - 1);
                e->nome_novo_tam = (int)texto_tamanho(e->nome_novo);
                e->renomeando = 1;
            }
            ui_marcar_redesenho();
            return;
        }
    }

    /* Mover (a partir de /usuario; "notas" protegida) */
    if (!e->modo_salvar && !e->modo_mover && dentro_de_usuario(e->caminho) &&
        e->selecionado >= 0 && e->selecionado < e->quantidade && y >= 8 && y < 32) {
        int largura = j->largura - JANELA_MARGEM_CONTEUDO * 2;
        if (x >= largura - 400 && x < largura - 320) {
            vfs_entrada_t *entrada = &e->entradas[e->selecionado];
            if (entrada->tipo == 2 && texto_comparar(entrada->nome, "notas") == 0 &&
                texto_comparar(e->caminho, "/usuario") == 0) {
                /* notas protegida: sem ação */
            } else {
                char caminho[128];
                juntar_caminho(e->caminho, entrada->nome, caminho, sizeof(caminho));
                ui_abrir_seletor_mover(caminho);
            }
            ui_marcar_redesenho();
            return;
        }
    }

    /* Nova pasta (a partir de /usuario) */
    if (!e->modo_salvar && !e->modo_mover && dentro_de_usuario(e->caminho) && y >= 8 && y < 32) {
        int largura = j->largura - JANELA_MARGEM_CONTEUDO * 2;
        if (x >= largura - 310 && x < largura - 220) {
            char caminho[128];
            int n = 1;
            do {
                formatar(caminho, sizeof(caminho), "%s/pasta-%d", e->caminho, n++);
            } while (vfs_existe(caminho) && n < 100);
            vfs_criar_diretorio(caminho);
            arquivos_atualizar(e);
            arquivos_marcar_sujo();
            ui_marcar_redesenho();
            return;
        }
    }

    /* Excluir (a partir de /usuario; pasta "notas" protegida) */
    if (!e->modo_salvar && !e->modo_mover && dentro_de_usuario(e->caminho) &&
        e->selecionado >= 0 && e->selecionado < e->quantidade && y >= 8 && y < 32) {
        int largura = j->largura - JANELA_MARGEM_CONTEUDO * 2;
        if (x >= largura - 210 && x < largura - 130) {
            vfs_entrada_t *entrada = &e->entradas[e->selecionado];
            if (entrada->tipo == 2 && texto_comparar(entrada->nome, "notas") == 0 &&
                texto_comparar(e->caminho, "/usuario") == 0) {
                /* notas protegida: sem ação */
            } else {
                char caminho[128];
                juntar_caminho(e->caminho, entrada->nome, caminho, sizeof(caminho));
                if (vfs_remover(caminho)) {
                    notificar("Arquivos", "Item excluído.");
                    arquivos_atualizar(e);
                    arquivos_marcar_sujo();
                } else {
                    notificar("Arquivos", "Não foi possível excluir.");
                }
            }
            ui_marcar_redesenho();
            return;
        }
    }

    /* clicar na barra de caminho sobe um nível (sem botão "Voltar") */
    if (y >= 0 && y < 40) {
        if (e->modo_salvar || e->modo_mover) {
            if (texto_comparar(e->caminho, "/usuario") != 0)
                subir_diretorio(e);
        } else {
            subir_diretorio(e);
        }
        ui_marcar_redesenho();
        return;
    }

    if (y >= 48) {
        int indice = (y - 48) / 26;
        if (indice >= 0 && indice < e->quantidade) {
            u64 agora = temporizador_tiques();
            if (e->ultima_linha == indice && agora - e->ultimo_clique < 100) {
                e->selecionado = indice;
                /* em modo salvar, só navega em pastas (não abre arquivo) */
                if (!(e->modo_salvar && e->entradas[indice].tipo != 2))
                    abrir_selecionado(e);
                e->ultimo_clique = 0;
            } else {
                e->selecionado = indice;
                e->ultimo_clique = agora;
                e->ultima_linha = indice;
                if (e->entradas[indice].tipo != 2) {
                    char caminho[128];
                    juntar_caminho(e->caminho, e->entradas[indice].nome, caminho, sizeof(caminho));
                    e->tamanho_previa = vfs_ler(caminho, e->previa, sizeof(e->previa) - 1);
                    if (e->tamanho_previa < 0)
                        e->tamanho_previa = 0;
                    e->previa[e->tamanho_previa] = 0;
                }
            }
        }
    }
    ui_marcar_redesenho();
}

const aplicativo_t app_arquivos = {
    .id = "arquivos",
    .nome = "Arquivos",
    .descricao = "Arquivos da ISO",
    .icone = ICONE_ARQUIVOS,
    .largura_padrao = 720,
    .altura_padrao = 460,
    .iniciar = arquivos_iniciar,
    .desenhar = arquivos_desenhar,
    .evento = arquivos_evento,
};
