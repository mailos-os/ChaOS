/* ==========================================================================
 * ChaOS / Mailos - Aplicativo Notas (editor de texto simples)
 * ========================================================================== */
#include "../ui.h"
#include "../apps/apps.h"
#include "../icone.h"
#include "../../memoria/monte.h"
#include "../../sistema_arquivos/vfs.h"
#include "../../arquitetura/temporizador.h"
#include "../../lib/texto.h"
#include "../../lib/formatar.h"

#define MAX_TEXTO 4096

typedef struct {
    char caminho[128];
    char texto[MAX_TEXTO];
    int tamanho;
    int cursor;
    int modificado;
    int linhas_visiveis;
} estado_notas_t;

static void notas_carregar(estado_notas_t *e)
{
    e->tamanho = vfs_ler(e->caminho, e->texto, MAX_TEXTO - 1);
    if (e->tamanho < 0)
        e->tamanho = 0;
    e->texto[e->tamanho] = 0;
    e->cursor = e->tamanho;
    e->modificado = 0;
}

static void notas_iniciar(janela_t *j)
{
    estado_notas_t *e = alocar_zero(sizeof(*e));
    j->estado = e;
    e->caminho[0] = 0;
    e->texto[0] = 0;
    e->tamanho = 0;
    e->cursor = 0;
    e->modificado = 0;
    if (j->argumento[0]) {
        texto_copiar_n(e->caminho, j->argumento, sizeof(e->caminho) - 1);
        if (!vfs_existe(e->caminho))
            vfs_criar_arquivo(e->caminho);
        notas_carregar(e);
    }
}

static void notas_salvar(estado_notas_t *e)
{
    if (!e->caminho[0])
        return;
    if (!vfs_existe(e->caminho))
        vfs_criar_arquivo(e->caminho);
    vfs_escrever(e->caminho, e->texto, (u32)e->tamanho);
    e->modificado = 0;
    arquivos_marcar_sujo();
}

void notas_salvar_no_diretorio(janela_t *j, const char *diretorio)
{
    if (!j || !j->estado)
        return;
    estado_notas_t *e = j->estado;
    char caminho[128];
    int n = 1;
    do {
        formatar(caminho, sizeof(caminho), "%s/nota-%d.txt", diretorio, n++);
    } while (vfs_existe(caminho) && n < 100);
    texto_copiar_n(e->caminho, caminho, sizeof(e->caminho) - 1);
    vfs_criar_arquivo(e->caminho);
    vfs_escrever(e->caminho, e->texto, (u32)e->tamanho);
    e->modificado = 0;
    arquivos_marcar_sujo();
}

static void notas_inserir(estado_notas_t *e, const char *dados, int n)
{
    if (e->tamanho + n >= MAX_TEXTO)
        return;
    memoria_mover(e->texto + e->cursor + n, e->texto + e->cursor,
                  (tamanho_t)(e->tamanho - e->cursor));
    memoria_copiar(e->texto + e->cursor, dados, (tamanho_t)n);
    e->tamanho += n;
    e->cursor += n;
    e->texto[e->tamanho] = 0;
    e->modificado = 1;
}

static int inicio_utf8(const char *texto, int indice)
{
    while (indice > 0 && ((u8)texto[indice] & 0xC0) == 0x80)
        indice--;
    return indice;
}

static int proximo_utf8(const char *texto, int indice, int tamanho)
{
    if (indice >= tamanho)
        return tamanho;
    indice++;
    while (indice < tamanho && ((u8)texto[indice] & 0xC0) == 0x80)
        indice++;
    return indice;
}

static void notas_evento(janela_t *j, evento_ui_t *ev)
{
    estado_notas_t *e = j->estado;

    if (ev->tipo == EVENTO_MOUSE_BOTAO && ev->pressionado) {
        int largura = j->largura - JANELA_MARGEM_CONTEUDO * 2;
        /* botão Salvar na barra de ferramentas */
        if (ev->x >= largura - 200 && ev->x < largura - 120 && ev->y >= 0 && ev->y < 30) {
            if (e->caminho[0])
                notas_salvar(e);
            else
                ui_abrir_seletor_salvar(j);
            ui_marcar_redesenho();
            return;
        }
    }

    if (ev->tipo != EVENTO_TECLA)
        return;
    u32 codigo = ev->tecla.codigo;

    if (ev->tecla.ctrl && (codigo == 's' || codigo == 'S')) {
        if (e->caminho[0])
            notas_salvar(e);
        else
            ui_abrir_seletor_salvar(j);
        ui_marcar_redesenho();
        return;
    }

    switch (codigo) {
    case TECLA_ENTER: {
        char quebra = '\n';
        notas_inserir(e, &quebra, 1);
        break;
    }
    case TECLA_BACKSPACE:
        if (e->cursor > 0) {
            int anterior = inicio_utf8(e->texto, e->cursor - 1);
            int n = e->cursor - anterior;
            memoria_mover(e->texto + anterior, e->texto + e->cursor,
                          (tamanho_t)(e->tamanho - e->cursor));
            e->tamanho -= n;
            e->cursor = anterior;
            e->texto[e->tamanho] = 0;
            e->modificado = 1;
        }
        break;
    case TECLA_DELETE:
        if (e->cursor < e->tamanho) {
            int proximo = proximo_utf8(e->texto, e->cursor, e->tamanho);
            int n = proximo - e->cursor;
            memoria_mover(e->texto + e->cursor, e->texto + proximo,
                          (tamanho_t)(e->tamanho - proximo));
            e->tamanho -= n;
            e->texto[e->tamanho] = 0;
            e->modificado = 1;
        }
        break;
    case TECLA_ESQUERDA:
        e->cursor = inicio_utf8(e->texto, e->cursor > 0 ? e->cursor - 1 : 0);
        break;
    case TECLA_DIREITA:
        e->cursor = proximo_utf8(e->texto, e->cursor, e->tamanho);
        break;
    case TECLA_HOME: {
        int i = e->cursor;
        while (i > 0 && e->texto[i - 1] != '\n')
            i--;
        e->cursor = i;
        break;
    }
    case TECLA_FIM: {
        int i = e->cursor;
        while (i < e->tamanho && e->texto[i] != '\n')
            i++;
        e->cursor = i;
        break;
    }
    case TECLA_CIMA: {
        int coluna = 0;
        int i = e->cursor;
        while (i > 0 && e->texto[i - 1] != '\n') {
            i--;
            coluna++;
        }
        if (i == 0)
            break;
        i--; /* pula a quebra */
        while (i > 0 && e->texto[i - 1] != '\n')
            i--;
        e->cursor = i + coluna;
        if (e->cursor > e->tamanho)
            e->cursor = e->tamanho;
        break;
    }
    case TECLA_BAIXO: {
        int coluna = 0;
        int i = e->cursor;
        while (i > 0 && e->texto[i - 1] != '\n') {
            i--;
            coluna++;
        }
        while (i < e->tamanho && e->texto[i] != '\n')
            i++;
        if (i >= e->tamanho)
            break;
        i++;
        int destino = i;
        while (destino < e->tamanho && e->texto[destino] != '\n' && coluna > 0) {
            destino = proximo_utf8(e->texto, destino, e->tamanho);
            coluna--;
        }
        e->cursor = destino;
        break;
    }
    default:
        if (codigo >= 32 && codigo < 127) {
            char c = (char)codigo;
            notas_inserir(e, &c, 1);
        }
        break;
    }
    ui_marcar_redesenho();
}

static void notas_desenhar(janela_t *j, superficie_t *s, int x, int y, int largura, int altura)
{
    estado_notas_t *e = j->estado;
    tema_t *t = tema_atual();

    desenhar_retangulo(s, x, y, largura, altura, t->fundo_secundario);

    /* barra de ferramentas */
    desenhar_retangulo(s, x, y, largura, 30, t->superficie_alta);
    desenhar_icone(s, x + 10, y + 8, 14, ICONE_DOCUMENTO, t->destaque);
    const char *nome = e->caminho[0] ? e->caminho : "(sem nome)";
    desenhar_texto(s, x + 30, y + 11, nome, t->texto, 1);
    widget_botao(s, x + largura - 190, y + 5, 60, 20, "Salvar", 0, 0);
    const char *status = e->modificado ? "Modificado" : "Salvo";
    desenhar_texto(s, x + largura - medir_texto(status, 1) - 12, y + 11, status,
                   e->modificado ? t->aviso : t->sucesso, 1);
    desenhar_retangulo(s, x, y + 30, largura, 1, t->borda);

    /* área de texto */
    int tx = x + 12;
    int ty = y + 42;
    int altura_linha = 12;
    int max_linhas = (altura - 52) / altura_linha;
    if (max_linhas < 1)
        max_linhas = 1;

    /* calcula a linha do cursor para rolar */
    int linha_cursor = 0;
    for (int i = 0; i < e->cursor && i < e->tamanho; i++)
        if (e->texto[i] == '\n')
            linha_cursor++;
    int primeira = linha_cursor >= max_linhas ? linha_cursor - max_linhas + 1 : 0;

    int linha = 0, coluna = 0;
    int i = 0;
    for (;;) {
        int visivel = linha >= primeira && linha - primeira < max_linhas;
        int dy = ty + (linha - primeira) * altura_linha;

        if (visivel && i == e->cursor && (temporizador_tiques() / 50) % 2 == 0)
            desenhar_retangulo(s, tx + coluna * 6, dy - 1, 2, 10, t->destaque);

        if (i >= e->tamanho)
            break;

        if (e->texto[i] == '\n') {
            linha++;
            coluna = 0;
            i++;
            continue;
        }

        u32 ponto;
        int usado = utf8_decodificar(e->texto + i, &ponto);
        if (visivel) {
            char temporario[5];
            for (int k = 0; k < usado; k++)
                temporario[k] = e->texto[i + k];
            temporario[usado] = 0;
            desenhar_texto(s, tx + coluna * 6, dy, temporario, t->texto, 1);
        }
        i += usado;
        coluna++;
    }
}

const aplicativo_t app_notas = {
    .id = "notas",
    .nome = "Notas",
    .descricao = "Editor de texto",
    .icone = ICONE_NOTAS,
    .largura_padrao = 640,
    .altura_padrao = 460,
    .iniciar = notas_iniciar,
    .desenhar = notas_desenhar,
    .evento = notas_evento,
};
