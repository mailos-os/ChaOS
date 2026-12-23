/* ==========================================================================
 * ChaOS / Mailos - Interface principal
 * --------------------------------------------------------------------------
 * Área de trabalho, papel de parede, ícones, barra de tarefas, menu
 * principal, notificações, cursor e laço de eventos da interface.
 * ========================================================================== */
#include "ui.h"
#include "icone.h"
#include "apps/apps.h"
#include "../drivers/video.h"
#include "../drivers/teclado.h"
#include "../drivers/mouse.h"
#include "../drivers/rtc.h"
#include "../memoria/monte.h"
#include "../arquitetura/temporizador.h"
#include "../lib/texto.h"
#include "../lib/formatar.h"
#include "../processos/processo.h"
#include "../versao.h"
#include "../io.h"

#define MAX_NOTIFICACOES 4
#define DURACAO_NOTIFICACAO 600 /* tiques (6 s a 100 Hz) */

typedef struct {
    char titulo[48];
    char mensagem[96];
    u64 criada;
    int ativa;
} notificacao_t;

static int redesenho = 1;
static int cursor_mudou;

/* Região sob o cursor: guardada para restaurar sem redesenhar a tela toda. */
static u32 cursor_fundo[12 * 18];
static int cursor_fundo_x;
static int cursor_fundo_y;
static int cursor_fundo_largura;
static int cursor_fundo_altura;
static int cursor_fundo_valido;
static u32 *papel_cache;
static int papel_largura;
static int papel_altura;
static const tema_t *papel_tema;

static janela_t *janela_arrastada;
static janela_t *janela_salvando;
static char caminho_movendo[128];
static int arrasto_dx;
static int arrasto_dy;
static int mouse_anterior_x;
static int mouse_anterior_y;

static int brilho = 100;
static int desligando;

static notificacao_t notificacoes[MAX_NOTIFICACOES];
static int notificacoes_quantidade;

#define NOTIF_BG_W 360
#define NOTIF_BG_H 100
static u32 notif_fundo[NOTIF_BG_W * NOTIF_BG_H];
static int notif_fundo_x;
static int notif_fundo_y;
static int notif_fundo_w;
static int notif_fundo_h;
static int notif_fundo_valido;

/* --------------------------------------------------------------------------
 * Utilidades
 * -------------------------------------------------------------------------- */
void ui_marcar_redesenho(void)
{
    redesenho = 1;
}

tema_t *ui_tema(void)
{
    return tema_atual();
}

void ui_alternar_tema(void)
{
    int proximo = 0;
    tema_t *atual = tema_atual();
    for (int i = 0; i < tema_quantidade(); i++) {
        if (tema_nome(i) == atual->nome) {
            proximo = (i + 1) % tema_quantidade();
            break;
        }
    }
    tema_definir(proximo);
    ui_marcar_redesenho();
}

int ui_brilho(void)
{
    return brilho;
}

void ui_definir_brilho(int valor)
{
    if (valor < 25)
        valor = 25;
    if (valor > 100)
        valor = 100;
    brilho = valor;
    ui_marcar_redesenho();
}

/* Atenuação de brilho (preto com alfa) sobre uma região já desenhada. Usada
 * tanto no redesenho completo quanto na atualização parcial da barra: sem a
 * mesma atenuação nos dois caminhos, a barra voltava ao brilho normal a cada
 * tique do relógio enquanto o resto da tela continuava escurecido. */
static void atenuar_regiao(superficie_t *s, int x, int y, int largura, int altura)
{
    if (brilho < 100)
        desenhar_retangulo_alfa(s, x, y, largura, altura, COR_PRETA,
                                (u8)((100 - brilho) * 22 / 10));
}

static int em_retangulo(int px, int py, int x, int y, int largura, int altura)
{
    return px >= x && py >= y && px < x + largura && py < y + altura;
}

/* --------------------------------------------------------------------------
 * Notificações
 * -------------------------------------------------------------------------- */
void notificar(const char *titulo, const char *mensagem)
{
    int indice;
    if (notificacoes_quantidade < MAX_NOTIFICACOES) {
        indice = notificacoes_quantidade++;
    } else {
        /* substitui a mais antiga */
        indice = 0;
        for (int i = 1; i < MAX_NOTIFICACOES; i++)
            if (notificacoes[i].criada < notificacoes[indice].criada)
                indice = i;
    }
    texto_copiar_n(notificacoes[indice].titulo, titulo, sizeof(notificacoes[indice].titulo) - 1);
    texto_copiar_n(notificacoes[indice].mensagem, mensagem, sizeof(notificacoes[indice].mensagem) - 1);
    notificacoes[indice].criada = temporizador_tiques();
    notificacoes[indice].ativa = 1;
    ui_marcar_redesenho();
}

static int notificacao_animar = 0;

static void retangulo_notificacoes(int *x, int *y, int *largura, int *altura)
{
    tema_t *t = tema_atual();
    int w = 320;
    int h_item = 66;
    int gap = 10;
    int n = notificacoes_quantidade;
    if (n < 1)
        n = 1;
    *largura = w + 20; /* margem sombra */
    *altura = n * h_item + (n - 1) * gap + 20;
    *x = ((int)video_largura() - w) / 2 - 10;
    *y = t->altura_barra + 12 - 10;
    if (*x < 0) *x = 0;
    if (*y < 0) *y = 0;
    if (*largura > NOTIF_BG_W) *largura = NOTIF_BG_W;
    if (*altura > NOTIF_BG_H) *altura = NOTIF_BG_H;
}

static void salvar_fundo_notificacao(superficie_t *s)
{
    int x,y,w,h;
    retangulo_notificacoes(&x,&y,&w,&h);
    if (x + w > s->largura) w = s->largura - x;
    if (y + h > s->altura) h = s->altura - y;
    if (w <= 0 || h <= 0) { notif_fundo_valido = 0; return; }
    for (int linha = 0; linha < h; linha++) {
        const u32 *origem = s->pixels + (tamanho_t)(y + linha) * s->passo + x;
        memoria_copiar(notif_fundo + linha * w, origem, (tamanho_t)w * sizeof(u32));
    }
    notif_fundo_x = x; notif_fundo_y = y; notif_fundo_w = w; notif_fundo_h = h;
    notif_fundo_valido = 1;
}

static void restaurar_fundo_notificacao(superficie_t *s)
{
    if (!notif_fundo_valido) return;
    for (int linha = 0; linha < notif_fundo_h; linha++) {
        u32 *destino = s->pixels + (tamanho_t)(notif_fundo_y + linha) * s->passo + notif_fundo_x;
        memoria_copiar(destino, notif_fundo + linha * notif_fundo_w, (tamanho_t)notif_fundo_w * sizeof(u32));
    }
}

static void atualizar_notificacoes(void)
{
    u64 agora = temporizador_tiques();
    static int ultima_quantidade = 0;
    static u64 ultima_atualizacao = 0;
    int escritos = 0;

    /* Verifica/atualiza a cada 0,5 s: anima a barra de contagem sem
     * apresentar a tela inteira (só a região da notificação). */
    if (agora - ultima_atualizacao < 50)
        return;
    ultima_atualizacao = agora;

    for (int i = 0; i < notificacoes_quantidade; i++) {
        if (!notificacoes[i].ativa)
            continue;
        if (agora - notificacoes[i].criada > DURACAO_NOTIFICACAO) {
            notificacoes[i].ativa = 0;
            continue;
        }
        if (escritos != i)
            notificacoes[escritos] = notificacoes[i];
        escritos++;
    }
    notificacoes_quantidade = escritos;

    if (notificacoes_quantidade != ultima_quantidade) {
        /* surgiu/sumiu: redesenho completo */
        redesenho = 1;
        notificacao_animar = 0;
    } else if (notificacoes_quantidade > 0) {
        /* animação da notificação: redesenho completo (mais seguro) */
        redesenho = 1;
    }
    ultima_quantidade = notificacoes_quantidade;
}

/* --------------------------------------------------------------------------
 * Papel de parede
 * -------------------------------------------------------------------------- */
static u32 semente_aleatoria = 0xC0FFEEu;

static u32 proximo_aleatorio(void)
{
    semente_aleatoria = semente_aleatoria * 1664525u + 1013904223u;
    return semente_aleatoria;
}

static void gerar_papel_parede(void)
{
    tema_t *t = tema_atual();
    int largura = (int)video_largura();
    int altura = (int)video_altura();

    if (papel_cache && papel_largura == largura && papel_altura == altura && papel_tema == t)
        return; /* já gerado: regenerar custa ~1 milhão de operações e engasga o mouse */

    if (papel_cache)
        liberar(papel_cache);
    papel_cache = alocar((tamanho_t)largura * altura * sizeof(u32));
    papel_largura = largura;
    papel_altura = altura;
    papel_tema = t;
    if (!papel_cache)
        return;

    superficie_t papel = superficie_criar(papel_cache, largura, altura, largura);
    desenhar_gradiente_vertical(&papel, 0, 0, largura, altura, t->parede_topo, t->parede_base);

    /* aurora suave */
    desenhar_brilho_radial(&papel, largura * 3 / 4, altura / 5, altura / 2, t->parede_brilho, 55);
    desenhar_brilho_radial(&papel, largura / 5, altura * 2 / 3, altura / 2, t->destaque_secundario, 30);

    /* estrelas determinísticas */
    semente_aleatoria = 0xC0FFEEu;
    for (int i = 0; i < 150; i++) {
        int x = (int)(proximo_aleatorio() % (u32)largura);
        int y = (int)(proximo_aleatorio() % (u32)(altura * 2 / 3));
        u8 alfa = (u8)(40 + proximo_aleatorio() % 90);
        desenhar_pixel_alfa(&papel, x, y, COR_BRANCA, alfa);
        if (i % 7 == 0) {
            desenhar_pixel_alfa(&papel, x + 1, y, COR_BRANCA, (u8)(alfa / 2));
            desenhar_pixel_alfa(&papel, x, y + 1, COR_BRANCA, (u8)(alfa / 2));
        }
    }
}

/* --------------------------------------------------------------------------
 * Cursor
 * -------------------------------------------------------------------------- */
static const char *const seta_cursor[] = {
    "#...........", "##..........", "#*#.........", "#**#........",
    "#***#.......", "#****#......", "#*****#.....", "#******#....",
    "#*******#...", "#********#..", "#*****#####.", "#**#**#.....",
    "#*#.#**#....", "##..#**#....", "#....#**#...", ".....#**#...",
    "......#*#...", ".......#....",
};

static void desenhar_cursor(superficie_t *s, int x, int y)
{
    for (int linha = 0; linha < (int)(sizeof(seta_cursor) / sizeof(seta_cursor[0])); linha++) {
        const char *arte = seta_cursor[linha];
        for (int coluna = 0; arte[coluna]; coluna++) {
            if (arte[coluna] == '#')
                desenhar_pixel(s, x + coluna, y + linha, COR_PRETA);
            else if (arte[coluna] == '*')
                desenhar_pixel(s, x + coluna, y + linha, COR_BRANCA);
        }
    }
}

/* Restaura o fundo salvo por baixo do cursor no buffer traseiro. */
static void restaurar_fundo_cursor(superficie_t *s)
{
    for (int linha = 0; linha < cursor_fundo_altura; linha++) {
        u32 *destino = s->pixels + (tamanho_t)(cursor_fundo_y + linha) * s->passo + cursor_fundo_x;
        memoria_copiar(destino, cursor_fundo + linha * cursor_fundo_largura,
                       (tamanho_t)cursor_fundo_largura * sizeof(u32));
    }
}

/* Atualiza só a região do cursor: restaura o fundo salvo, guarda o novo fundo
 * e apresenta apenas os pequenos retângulos alterados. */
static void cursor_atualizar(void)
{
    superficie_t *s = video_trasero();
    estado_mouse_t mouse = mouse_estado();

    if (cursor_fundo_valido) {
        restaurar_fundo_cursor(s);
        video_apresentar_regiao(cursor_fundo_x, cursor_fundo_y, cursor_fundo_largura,
                                cursor_fundo_altura);
        cursor_fundo_valido = 0;
    }

    int largura = MIN(12, s->largura - mouse.x);
    int altura = MIN(18, s->altura - mouse.y);
    if (largura <= 0 || altura <= 0)
        return;

    for (int linha = 0; linha < altura; linha++) {
        const u32 *origem = s->pixels + (tamanho_t)(mouse.y + linha) * s->passo + mouse.x;
        memoria_copiar(cursor_fundo + linha * largura, origem, (tamanho_t)largura * sizeof(u32));
    }
    cursor_fundo_x = mouse.x;
    cursor_fundo_y = mouse.y;
    cursor_fundo_largura = largura;
    cursor_fundo_altura = altura;
    cursor_fundo_valido = 1;

    desenhar_cursor(s, mouse.x, mouse.y);
    video_apresentar_regiao(mouse.x, mouse.y, largura, altura);
}

/* --------------------------------------------------------------------------
 * Área de trabalho
 * -------------------------------------------------------------------------- */
#define MAX_ATALHOS 16
static int atalho_x[MAX_ATALHOS];
static int atalho_y[MAX_ATALHOS];
static int atalho_pos_inicializada;
static int atalho_selecionado = -1;
static int atalho_arrastando = -1;
static int atalho_arrasto_dx;
static int atalho_arrasto_dy;
static int atalho_arrasto_moveu;
static int atalhos(const aplicativo_t *const **lista);

static int atalhos_grade_colunas(int largura_item)
{
    int disponivel = (int)video_largura() - 20;
    int colunas = disponivel / (largura_item + 32);
    if (colunas < 1) colunas = 1;
    return colunas;
}

static int atalhos_grade_linhas(void)
{
    tema_t *t = tema_atual();
    int disponivel = (int)video_altura() - (14 + t->altura_barra) - 20;
    int linhas = disponivel / 100;
    if (linhas < 1) linhas = 1;
    return linhas;
}

static void atalhos_inicializar_posicoes(void)
{
    const aplicativo_t *const *apps;
    int total = atalhos(&apps);
    tema_t *t = tema_atual();
    int largura_item = 88;
    for (int i = 0; i < total; i++) {
        int w = medir_texto(apps[i]->nome, 1) + 20;
        if (w > largura_item) largura_item = w;
    }
    int linhas = atalhos_grade_linhas();
    int colunas = atalhos_grade_colunas(largura_item);
    int x0 = 18;
    int y0 = 14 + t->altura_barra;
    /* preenche por colunas (vertical), quebrando para a próxima coluna */
    for (int i = 0; i < total && i < MAX_ATALHOS; i++) {
        int col = i / linhas;
        int lin = i % linhas;
        if (col >= colunas) { /* fallback: continua em grade */
            col = colunas - 1;
            lin = i % linhas;
        }
        atalho_x[i] = x0 + col * (largura_item + 32);
        atalho_y[i] = y0 + lin * 100;
    }
    atalho_pos_inicializada = 1;
}

static void geometria_atalho(int indice, int *x, int *y)
{
    if (!atalho_pos_inicializada)
        atalhos_inicializar_posicoes();
    if (indice < 0) indice = 0;
    if (indice >= MAX_ATALHOS) indice = MAX_ATALHOS - 1;
    *x = atalho_x[indice];
    *y = atalho_y[indice];
}

static void atalho_ajustar_para_grade(int indice)
{
    if (indice < 0 || indice >= MAX_ATALHOS) return;
    const aplicativo_t *const *apps;
    int total = atalhos(&apps);
    tema_t *t = tema_atual();
    int largura_item = 88;
    for (int i = 0; i < total; i++) {
        int w = medir_texto(apps[i]->nome, 1) + 20;
        if (w > largura_item) largura_item = w;
    }
    int linhas = atalhos_grade_linhas();
    int colunas = atalhos_grade_colunas(largura_item);
    int x0 = 18;
    int y0 = 14 + t->altura_barra;
    int melhor_lin = -1;
    int melhor_col = -1;
    int melhor_dist = 0x7fffffff;
    for (int lin = 0; lin < linhas; lin++) {
        for (int col = 0; col < colunas; col++) {
            int sx = x0 + col * (largura_item + 32);
            int sy = y0 + lin * 100;
            int ocupado = 0;
            for (int j = 0; j < total && j < MAX_ATALHOS; j++) {
                if (j == indice) continue;
                if (atalho_x[j] == sx && atalho_y[j] == sy) { ocupado = 1; break; }
            }
            if (ocupado) continue;
            int dx = atalho_x[indice] - sx;
            int dy = atalho_y[indice] - sy;
            int dist = dx * dx + dy * dy;
            if (dist < melhor_dist) { melhor_dist = dist; melhor_lin = lin; melhor_col = col; }
        }
    }
    if (melhor_lin >= 0) {
        atalho_x[indice] = x0 + melhor_col * (largura_item + 32);
        atalho_y[indice] = y0 + melhor_lin * 100;
    }
}

/* Atalhos da área de trabalho: todos os aplicativos instalados, na ordem do
 * registro — a tela inicial sempre lista os ícones de todos os apps. */
static int atalhos(const aplicativo_t *const **lista)
{
    int quantidade;
    *lista = aplicativos_disponiveis(&quantidade);
    return quantidade;
}

static void desenhar_area_trabalho(superficie_t *s)
{
    tema_t *t = tema_atual();
    desenhar_retangulo(s, 0, 0, s->largura, s->altura, t->fundo);
    if (papel_cache) {
        for (int y = 0; y < s->altura && y < papel_altura; y++)
            memoria_copiar(s->pixels + (tamanho_t)y * s->passo,
                           papel_cache + (tamanho_t)y * papel_largura,
                           (tamanho_t)MIN(s->largura, papel_largura) * sizeof(u32));
    }

    int mouse_x = mouse_estado().x;
    int mouse_y = mouse_estado().y;
    const aplicativo_t *const *apps;
    int total_apps = atalhos(&apps);
    /* largura uniforme: cabe o nome mais longo, para todos os ícones */
    int largura_item = 72;
    for (int i = 0; i < total_apps; i++) {
        int w = medir_texto(apps[i]->nome, 1) + 20;
        if (w > largura_item)
            largura_item = w;
    }
    for (int i = 0; i < total_apps; i++) {
        int x, y;
        geometria_atalho(i, &x, &y);
        int largura_texto = medir_texto(apps[i]->nome, 1);
        int item_x = x + 28 - largura_item / 2;
        if (item_x < 4)
            item_x = 4;
        int texto_x = x + 28 - largura_texto / 2;
        if (texto_x < item_x + 6)
            texto_x = item_x + 6;

        int sobre = em_retangulo(mouse_x, mouse_y, item_x, y - 2, largura_item, 78);
        int selecionado = (atalho_selecionado == i);
        if (selecionado)
            desenhar_retangulo_arredondado_alfa(s, item_x, y - 2, largura_item, 78, 10,
                                                t->destaque, 45);
        else if (sobre)
            desenhar_retangulo_arredondado_alfa(s, item_x, y - 2, largura_item, 78, 10,
                                                COR_BRANCA, 18);
        desenhar_retangulo_arredondado_alfa(s, x + 4, y + 4, 48, 48, 14, t->superficie_alta, 200);
        desenhar_icone(s, x + 14, y + 14, 28, apps[i]->icone, t->destaque);
        desenhar_texto(s, texto_x, y + 58, apps[i]->nome, t->texto, 1);
    }
}

/* --------------------------------------------------------------------------
 * Calendário (popup abaixo do relógio da barra)
 * -------------------------------------------------------------------------- */
static int calendario_aberto;
static int calendario_mes;
static int calendario_ano;
static int calendario_dia_sel;

static int dia_da_semana_cal(int dia, int mes, int ano)
{
    if (mes < 3) {
        mes += 12;
        ano -= 1;
    }
    int k = ano % 100;
    int j2 = ano / 100;
    int h = (dia + 13 * (mes + 1) / 5 + k + k / 4 + j2 / 4 + 5 * j2) % 7;
    return (h + 6) % 7; /* 0=domingo */
}

static const char *nome_dia_semana_cal(int dia, int mes, int ano)
{
    static const char *const nomes[] = {"Domingo", "Segunda-feira", "Terça-feira",
                                        "Quarta-feira", "Quinta-feira", "Sexta-feira",
                                        "Sábado"};
    int d = dia_da_semana_cal(dia, mes, ano);
    if (d < 0 || d > 6)
        d = 0;
    return nomes[d];
}

static void geometria_calendario_popup(int *x, int *y, int *largura, int *altura)
{
    tema_t *t = tema_atual();
    *largura = 320;
    *altura = 300;
    *x = (int)video_largura() - *largura - 8;
    *y = t->altura_barra + 8;
}

static void desenhar_calendario_popup(superficie_t *s)
{
    if (!calendario_aberto)
        return;
    tema_t *t = tema_atual();
    int x, y, largura, altura;
    geometria_calendario_popup(&x, &y, &largura, &altura);
    data_hora_t agora;
    rtc_obter(&agora);

    desenhar_sombra(s, x, y, largura, altura, t->raio_painel);
    desenhar_retangulo_arredondado(s, x, y, largura, altura, t->raio_painel, t->superficie);
    desenhar_contorno_arredondado(s, x, y, largura, altura, t->raio_painel, t->borda);

    if (calendario_dia_sel < 1)
        calendario_dia_sel = 1;
    int dias_no_mes_sel = rtc_dias_no_mes((u8)calendario_mes, (u16)calendario_ano);
    if (calendario_dia_sel > dias_no_mes_sel)
        calendario_dia_sel = dias_no_mes_sel;

    char titulo[64];
    formatar(titulo, sizeof(titulo), "%s de %u", rtc_nome_mes((u8)calendario_mes),
             (u32)calendario_ano);
    desenhar_texto(s, x + 16, y + 14, titulo, t->texto, 1);
    desenhar_texto(s, x + 16, y + 30,
                   nome_dia_semana_cal(calendario_dia_sel, calendario_mes, calendario_ano),
                   t->texto_suave, 1);

    /* navegação */
    int bx = x + largura - 72;
    widget_botao(s, bx, y + 10, 26, 24, "<", 0, 0);
    widget_botao(s, bx + 32, y + 10, 26, 24, ">", 0, 0);

    static const char *const dias[] = {"D", "S", "T", "Q", "Q", "S", "S"};
    int largura_celula = (largura - 32) / 7;
    int grade_y = y + 54;
    for (int i = 0; i < 7; i++) {
        char dia[2] = {dias[i][0], 0};
        desenhar_texto(s, x + 16 + i * largura_celula + largura_celula / 2 - 3, grade_y, dia,
                       t->texto_suave, 1);
    }

    int dias_no_mes = rtc_dias_no_mes((u8)calendario_mes, (u16)calendario_ano);
    int primeiro = dia_da_semana_cal(1, calendario_mes, calendario_ano);
    for (int d = 1; d <= dias_no_mes; d++) {
        int posicao = primeiro + d - 1;
        int coluna = posicao % 7;
        int linha = posicao / 7;
        int cx = x + 16 + coluna * largura_celula;
        int cy = grade_y + 18 + linha * 30;

        int hoje = (d == agora.dia && calendario_mes == agora.mes &&
                    calendario_ano == agora.ano);
        int selecionado = (d == calendario_dia_sel);
        if (selecionado)
            desenhar_retangulo_arredondado(s, cx + 2, cy - 2, largura_celula - 4, 24, 6,
                                          t->destaque);
        else if (hoje)
            desenhar_contorno_arredondado(s, cx + 2, cy - 2, largura_celula - 4, 24, 6,
                                          t->destaque);

        char numero[4];
        formatar(numero, sizeof(numero), "%d", d);
        int ln = medir_texto(numero, 1);
        desenhar_texto(s, cx + (largura_celula - ln) / 2, cy + 4, numero,
                       selecionado ? COR_BRANCA : t->texto, 1);
    }

    char rodape[64];
    formatar(rodape, sizeof(rodape), "Hoje: %02u/%02u/%04u  %02u:%02u",
             (u32)agora.dia, (u32)agora.mes, (u32)agora.ano,
             (u32)agora.hora, (u32)agora.minuto);
    desenhar_texto(s, x + 16, y + altura - 22, rodape, t->texto_suave, 1);
}

/* --------------------------------------------------------------------------
 * Barra de tarefas
 * -------------------------------------------------------------------------- */
static void geometria_botao_janela(int indice, int *x, int *largura)
{
    int inicio = 8;
    int total = janela_quantidade();
    int disponivel = (int)video_largura() - inicio - 170;
    int por_janela = total ? disponivel / total : 0;
    if (por_janela > 170)
        por_janela = 170;
    if (por_janela < 70)
        por_janela = 70;
    *x = inicio + indice * (por_janela + 6);
    *largura = por_janela;
}

static void desenhar_barra_tarefas(superficie_t *s)
{
    tema_t *t = tema_atual();
    int y = 0; /* barra no topo da tela */

    desenhar_retangulo(s, 0, y, s->largura, t->altura_barra, t->barra_tarefas);
    /* borda separadora na face inferior (contra a área de trabalho) */
    desenhar_retangulo(s, 0, y + t->altura_barra - 1, s->largura, 1, t->borda);

    int my = y + 6, mh = t->altura_barra - 12;

    /* botões das janelas */
    janela_t *lista_janelas = janelas();
    for (int i = 0; i < janela_quantidade(); i++) {
        int x, largura;
        geometria_botao_janela(i, &x, &largura);
        janela_t *j = &lista_janelas[i];
        int ativo = j == janela_focada() && !j->minimizada;
        int sobre = em_retangulo(mouse_estado().x, mouse_estado().y, x, my, largura, mh);
        cor_t cor_fundo = ativo ? t->destaque : (sobre ? t->superficie_alta : t->superficie);
        desenhar_retangulo_arredondado(s, x, my, largura, mh, t->raio_botao, cor_fundo);
        desenhar_icone(s, x + 8, my + (mh - 14) / 2, 14, j->app->icone, ativo ? COR_BRANCA : t->destaque);
        char titulo[20];
        texto_copiar_n(titulo, j->titulo, sizeof(titulo) - 1);
        if (medir_texto(titulo, 1) > largura - 34)
            texto_copiar_n(titulo + 12, "...", 4);
        desenhar_texto(s, x + 28, my + (mh - 8) / 2, titulo, ativo ? COR_BRANCA : t->texto, 1);
    }

    /* relógio e áudio */
    data_hora_t agora;
    rtc_obter(&agora);
    char hora[16];
    formatar(hora, sizeof(hora), "%02u:%02u", (u32)agora.hora, (u32)agora.minuto);
    char data[40];
    formatar(data, sizeof(data), "%02u/%02u/%04u", (u32)agora.dia, (u32)agora.mes, (u32)agora.ano);

    int relogio_l = 96;
    int relogio_x = s->largura - relogio_l - 12;
    int sobre_relogio = em_retangulo(mouse_estado().x, mouse_estado().y,
                                     relogio_x, y, 100, t->altura_barra);
    if (sobre_relogio)
        desenhar_retangulo_arredondado(s, relogio_x, y + 4, 100, t->altura_barra - 8,
                                      t->raio_botao, t->superficie);
    desenhar_texto(s, relogio_x + 20, y + 10, hora, t->texto, 1);
    desenhar_texto(s, relogio_x + 4, y + 25, data, t->texto_suave, 1);
}

/* Redesenha apenas a barra de tarefas e apresenta só essa faixa. Usado quando
 * muda unicamente o relógio: redesenhar a tela inteira a cada segundo copiava
 * ~8 MiB (papel de parede + janelas + tela) e engasgava o cursor. */
static void atualizar_barra_relogio(void)
{
    superficie_t *s = video_trasero();
    tema_t *t = tema_atual();
    int y = 0; /* barra no topo */

    /* Se o cursor está sobre a barra, desfaz o desenho dele no buffer
     * traseiro antes de redesenhar, para não guardar conteúdo antigo no
     * fundo salvo; o próprio laço redesenha o cursor em seguida. */
    if (cursor_fundo_valido &&
        cursor_fundo_x < s->largura && cursor_fundo_x + cursor_fundo_largura > 0 &&
        cursor_fundo_y < t->altura_barra) {
        restaurar_fundo_cursor(s);
        cursor_fundo_valido = 0;
        cursor_mudou = 1;
    }

    desenhar_barra_tarefas(s);

    /* mesma atenuação de brilho do redesenho completo, senão a barra
     * apresentada aqui ficava mais clara que o resto da tela */
    atenuar_regiao(s, 0, y, s->largura, t->altura_barra);

    video_apresentar_regiao(0, y, s->largura, t->altura_barra);
}



/* --------------------------------------------------------------------------
 * Notificações (desenho)
 * -------------------------------------------------------------------------- */
static void desenhar_notificacoes(superficie_t *s)
{
    tema_t *t = tema_atual();
    for (int i = 0; i < notificacoes_quantidade; i++) {
        if (!notificacoes[i].ativa)
            continue;
        int largura = 320, altura = 66;
        int x = (s->largura - largura) / 2; /* centralizada na tela */
        int y = t->altura_barra + 12 + i * (altura + 10); /* logo abaixo da barra */
        desenhar_sombra(s, x, y, largura, altura, t->raio_painel);
        desenhar_retangulo_arredondado(s, x, y, largura, altura, t->raio_painel, t->superficie);
        desenhar_contorno_arredondado(s, x, y, largura, altura, t->raio_painel, t->borda);
        desenhar_retangulo_arredondado(s, x + 12, y + 12, 4, altura - 24, 2, t->destaque);
        desenhar_icone(s, x + 26, y + 14, 18, ICONE_SOBRE, t->destaque);
        desenhar_texto(s, x + 52, y + 12, notificacoes[i].titulo, t->texto, 1);
        desenhar_texto(s, x + 52, y + 30, notificacoes[i].mensagem, t->texto_suave, 1);
        u64 passado = temporizador_tiques() - notificacoes[i].criada;
        int restante = 100 - (int)(passado * 100 / DURACAO_NOTIFICACAO);
        if (restante < 0)
            restante = 0;
        desenhar_retangulo(s, x + 12, y + altura - 8, (largura - 24) * restante / 100, 3, t->destaque);
    }
}

/* --------------------------------------------------------------------------
 * Desenho completo
 * -------------------------------------------------------------------------- */
static void desenhar_tudo(void)
{
    superficie_t *s = video_trasero();
    gerar_papel_parede();
    desenhar_area_trabalho(s);
    janela_desenhar_todas(s);
    desenhar_barra_tarefas(s);

    if (notificacoes_quantidade > 0)
        salvar_fundo_notificacao(s);
    else
        notif_fundo_valido = 0;

    desenhar_notificacoes(s);
    desenhar_calendario_popup(s);

    atenuar_regiao(s, 0, 0, s->largura, s->altura);
}

/* --------------------------------------------------------------------------
 * Ações
 * -------------------------------------------------------------------------- */
static void abrir_app(const aplicativo_t *app)
{
    janela_criar(app);
    ui_marcar_redesenho();
}

void ui_abrir_app(const aplicativo_t *app)
{
    abrir_app(app);
}

void ui_abrir_seletor_salvar(janela_t *origem)
{
    janela_salvando = origem;
    janela_criar_com_argumento(&app_arquivos, "salvar:/usuario/notas");
    ui_marcar_redesenho();
}

janela_t *ui_janela_salvando(void)
{
    return janela_salvando;
}

void ui_limpar_seletor_salvar(void)
{
    janela_salvando = NULO;
}

void ui_abrir_seletor_mover(const char *caminho_origem)
{
    texto_copiar_n(caminho_movendo, caminho_origem, sizeof(caminho_movendo) - 1);
    janela_criar_com_argumento(&app_arquivos, "mover:/usuario");
    ui_marcar_redesenho();
}

const char *ui_caminho_movendo(void)
{
    return caminho_movendo;
}

void ui_limpar_seletor_mover(void)
{
    caminho_movendo[0] = 0;
}

void ui_desligar(void)
{
    desligando = 1;
    superficie_t *s = video_trasero();
    tema_t *t = tema_atual();
    desenhar_retangulo(s, 0, 0, s->largura, s->altura, t->fundo);
    desenhar_icone(s, s->largura / 2 - 32, s->altura / 2 - 70, 64, ICONE_LOGO, t->destaque);
    const char *despedida = "Até logo! Desligando o ChaOS...";
    desenhar_texto(s, s->largura / 2 - medir_texto(despedida, 2) / 2, s->altura / 2 + 10,
                   despedida, t->texto, 2);
    video_apresentar();

    /* desligamento via chamada de sistema (núcleo trata ACPI/QEMU) */
    sys_chamar(SYS_DESLIGAR, 0, 0, 0, 0, 0);
    for (;;)
        sys1(SYS_ESPERAR_MS, 1000);
}

void ui_reiniciar(void)
{
    /* mostra o aviso antes de reiniciar, como no desligamento */
    superficie_t *s = video_trasero();
    tema_t *t = tema_atual();
    desenhar_retangulo(s, 0, 0, s->largura, s->altura, t->fundo);
    desenhar_icone(s, s->largura / 2 - 32, s->altura / 2 - 70, 64, ICONE_LOGO, t->destaque);
    const char *aviso = "Reiniciando o ChaOS...";
    desenhar_texto(s, s->largura / 2 - medir_texto(aviso, 2) / 2, s->altura / 2 + 10,
                   aviso, t->texto, 2);
    video_apresentar();

    /* espera breve (~200ms) com a mensagem na tela */
    sys1(SYS_ESPERAR_MS, 200);

    /* reinício via chamada de sistema */
    sys_chamar(SYS_REINICIAR, 0, 0, 0, 0, 0);
    for (;;)
        sys1(SYS_ESPERAR_MS, 1000);
}

/* --------------------------------------------------------------------------
 * Eventos de mouse
 * -------------------------------------------------------------------------- */
static void tratar_mouse_botao(evento_mouse_t *m)
{
    if (m->botao != 0 || !m->pressionado)
        return;

    int x = m->x, y = m->y;
    tema_t *t = tema_atual();
    int barra_y = 0; /* barra no topo: ocupa y 0..altura_barra */

    /* barra de tarefas (topo) */
    if (y < t->altura_barra) {
        janela_t *lista_janelas = janelas();
        for (int i = 0; i < janela_quantidade(); i++) {
            int bx, bl;
            geometria_botao_janela(i, &bx, &bl);
            if (em_retangulo(x, y, bx, barra_y + 6, bl, t->altura_barra - 12)) {
                janela_t *j = &lista_janelas[i];
                if (j == janela_focada() && !j->minimizada)
                    j->minimizada = 1;
                else
                    janela_focar(j);
                ui_marcar_redesenho();
                return;
            }
        }

        int relogio_x = (int)video_largura() - 108;
        if (em_retangulo(x, y, relogio_x, barra_y, 100, t->altura_barra)) {
            if (calendario_aberto) {
                calendario_aberto = 0;
            } else {
                data_hora_t agora;
                rtc_obter(&agora);
                calendario_mes = agora.mes;
                calendario_ano = agora.ano;
                calendario_dia_sel = agora.dia;
                calendario_aberto = 1;
            }
            ui_marcar_redesenho();
            return;
        }
        return;
    }

    /* popup do calendário (abaixo da barra, canto direito) */
    if (calendario_aberto) {
        int cx, cy, cl, ca;
        geometria_calendario_popup(&cx, &cy, &cl, &ca);
        if (em_retangulo(x, y, cx, cy, cl, ca)) {
            int bx = cx + cl - 72;
            if (y >= cy + 10 && y <= cy + 34) {
                if (x >= bx && x < bx + 26) {
                    calendario_mes--;
                    if (calendario_mes < 1) { calendario_mes = 12; calendario_ano--; }
                } else if (x >= bx + 32 && x < bx + 58) {
                    calendario_mes++;
                    if (calendario_mes > 12) { calendario_mes = 1; calendario_ano++; }
                }
            } else {
                /* seleção de dia na grade */
                int largura_celula = (cl - 32) / 7;
                int grade_y = cy + 54;
                int rel_x = x - (cx + 16);
                int rel_y = y - (grade_y + 18);
                if (rel_x >= 0 && rel_y >= 0) {
                    int coluna = rel_x / largura_celula;
                    int linha = rel_y / 30;
                    if (coluna >= 0 && coluna < 7 && linha >= 0 && linha < 6) {
                        int primeiro = dia_da_semana_cal(1, calendario_mes, calendario_ano);
                        int dia = linha * 7 + coluna - primeiro + 1;
                        int max_dia = rtc_dias_no_mes((u8)calendario_mes, (u16)calendario_ano);
                        if (dia >= 1 && dia <= max_dia)
                            calendario_dia_sel = dia;
                    }
                }
            }
            ui_marcar_redesenho();
            return;
        }
        /* clique fora fecha o popup e segue o processamento do clique */
        calendario_aberto = 0;
        ui_marcar_redesenho();
    }

    /* atalhos da área de trabalho (só quando o clique não está sobre uma janela) */
    if (!janela_no_ponto(x, y)) {
        const aplicativo_t *const *apps;
        int total_apps = atalhos(&apps);
        int largura_item = 72;
        for (int i = 0; i < total_apps; i++) {
            int w = medir_texto(apps[i]->nome, 1) + 20;
            if (w > largura_item)
                largura_item = w;
        }
        int clicou_icone = -1;
        for (int i = 0; i < total_apps; i++) {
            int ix, iy;
            geometria_atalho(i, &ix, &iy);
            int item_x = ix + 28 - largura_item / 2;
            if (item_x < 4)
                item_x = 4;
            if (em_retangulo(x, y, item_x, iy - 2, largura_item, 78)) {
                clicou_icone = i;
                break;
            }
        }
        if (clicou_icone >= 0) {
            if (atalho_selecionado == clicou_icone) {
                /* já selecionado: abre o app */
                int abrir = atalho_selecionado;
                atalho_selecionado = -1;
                atalho_arrastando = -1;
                abrir_app(apps[abrir]);
                return;
            }
            /* seleciona e prepara arrasto */
            atalho_selecionado = clicou_icone;
            atalho_arrastando = clicou_icone;
            {
                int ix, iy;
                geometria_atalho(clicou_icone, &ix, &iy);
                atalho_arrasto_dx = x - ix;
                atalho_arrasto_dy = y - iy;
            }
            atalho_arrasto_moveu = 0;
            ui_marcar_redesenho();
            return;
        } else {
            if (atalho_selecionado != -1) {
                atalho_selecionado = -1;
                ui_marcar_redesenho();
            }
        }
    }

    /* janelas */
    janela_t *j = janela_no_ponto(x, y);
    if (!j)
        return;

    janela_focar(j);

    int botao = janela_botao_em(j, x, y);
    if (botao == 1) {
        janela_fechar(j);
        return;
    }
    if (botao == 2) {
        if (!j->maximizada) {
            j->x_restaurado = j->x;
            j->y_restaurado = j->y;
            j->largura_restaurada = j->largura;
            j->altura_restaurada = j->altura;
            j->x = t->margem;
            j->y = t->margem + t->altura_barra;
            j->largura = (int)video_largura() - 2 * t->margem;
            j->altura = (int)video_altura() - t->altura_barra - 2 * t->margem;
            j->maximizada = 1;
        } else {
            j->x = j->x_restaurado;
            j->y = j->y_restaurado;
            j->largura = j->largura_restaurada;
            j->altura = j->altura_restaurada;
            j->maximizada = 0;
        }
        ui_marcar_redesenho();
        return;
    }
    if (botao == 3) {
        j->minimizada = 1;
        ui_marcar_redesenho();
        return;
    }

    if (janela_barra_titulo_em(j, x, y)) {
        janela_arrastada = j;
        arrasto_dx = x - j->x;
        arrasto_dy = y - j->y;
        return;
    }

    evento_ui_t e;
    memoria_preencher(&e, 0, sizeof(e));
    e.tipo = EVENTO_MOUSE_BOTAO;
    e.x = x - j->x - JANELA_MARGEM_CONTEUDO;
    e.y = y - j->y - JANELA_ALTURA_TITULO;
    e.botao = 0;
    e.pressionado = 1;
    janela_enviar_evento(j, &e);
    ui_marcar_redesenho();
}

/* --------------------------------------------------------------------------
 * Eventos de teclado
 * -------------------------------------------------------------------------- */
static void tratar_tecla(evento_tecla_t *t)
{
    if (t->codigo == TECLA_ESCAPE && calendario_aberto) {
        calendario_aberto = 0;
        ui_marcar_redesenho();
        return;
    }
    janela_t *j = janela_focada();
    if (!j)
        return;
    evento_ui_t e;
    memoria_preencher(&e, 0, sizeof(e));
    e.tipo = EVENTO_TECLA;
    e.tecla = *t;
    janela_enviar_evento(j, &e);
    ui_marcar_redesenho();
}

/* --------------------------------------------------------------------------
 * Inicialização e laço principal
 * -------------------------------------------------------------------------- */
void ui_iniciar(void)
{
    janela_iniciar();
    tema_iniciar();
    janela_arrastada = NULO;
    notificacoes_quantidade = 0;
    brilho = 100;

    estado_mouse_t mouse = mouse_estado();
    mouse_anterior_x = mouse.x;
    mouse_anterior_y = mouse.y;

    notificar("Bem-vindo ao ChaOS", "Sistema iniciado.");
}

static void processar_mouse_movimento(void)
{
    estado_mouse_t mouse = mouse_estado();
    int mudou = mouse.x != mouse_anterior_x || mouse.y != mouse_anterior_y;
    if (mudou && janela_arrastada) {
        if (!janela_arrastada->maximizada) {
            janela_arrastada->x = mouse.x - arrasto_dx;
            janela_arrastada->y = mouse.y - arrasto_dy;
            if (janela_arrastada->y < tema_atual()->altura_barra)
                janela_arrastada->y = tema_atual()->altura_barra;
            if (janela_arrastada->x < -janela_arrastada->largura + 60)
                janela_arrastada->x = -janela_arrastada->largura + 60;
        }
        redesenho = 1;
    } else if (mudou && atalho_arrastando >= 0 && atalho_arrastando < MAX_ATALHOS) {
        int nx = mouse.x - atalho_arrasto_dx;
        int ny = mouse.y - atalho_arrasto_dy;
        tema_t *t = tema_atual();
        if (ny < t->altura_barra + 4) ny = t->altura_barra + 4;
        if (nx < 4) nx = 4;
        if (nx > (int)video_largura() - 40) nx = (int)video_largura() - 40;
        if (ny > (int)video_altura() - 40) ny = (int)video_altura() - 40;
        if (nx != atalho_x[atalho_arrastando] || ny != atalho_y[atalho_arrastando]) {
            atalho_x[atalho_arrastando] = nx;
            atalho_y[atalho_arrastando] = ny;
            atalho_arrasto_moveu = 1;
        }
        redesenho = 1;
    } else if (mudou) {
        cursor_mudou = 1;
    }
    mouse_anterior_x = mouse.x;
    mouse_anterior_y = mouse.y;
}

void ui_executar(void)
{
    u8 ultimo_segundo = 255;
    for (;;) {
        evento_tecla_t tecla;
        while (teclado_ler_evento(&tecla)) {
            tratar_tecla(&tecla);
            redesenho = 1;
        }

        evento_mouse_t mouse_evento;
        while (mouse_ler_evento(&mouse_evento)) {
            if (mouse_evento.botao == 0 && !mouse_evento.pressionado) {
                janela_arrastada = NULO;
                if (atalho_arrastando >= 0) {
                    atalho_ajustar_para_grade(atalho_arrastando);
                    ui_marcar_redesenho();
                }
                atalho_arrastando = -1;
            }
            tratar_mouse_botao(&mouse_evento);
            redesenho = 1;
        }

        processar_mouse_movimento();
        atualizar_notificacoes();

        /* Monitor do Sistema atualiza sozinho enquanto estiver em foco */
        {
            static u64 ultimo_monitor = 0;
            u64 agora = temporizador_tiques();
            if (janela_focada() && janela_focada()->app == &app_monitor) {
                if (agora - ultimo_monitor >= 100) {
                    ultimo_monitor = agora;
                    redesenho = 1;
                }
            } else {
                ultimo_monitor = agora;
            }
        }

        u8 segundo_agora = rtc_segundo();
        if (segundo_agora != ultimo_segundo) {
            ultimo_segundo = segundo_agora;
            if (!redesenho)
                redesenho = 1; /* relógio mudou: redesenho completo (mais seguro) */
        }

        if (redesenho && !desligando) {
            desenhar_tudo();
            video_apresentar();
            redesenho = 0;
            notificacao_animar = 0;
            cursor_fundo_valido = 0; /* a cena inteira foi redesenhada */
            cursor_mudou = 1;
        }
        if (cursor_mudou && !desligando) {
            cursor_atualizar();
            cursor_mudou = 0;
        }

        sys1(SYS_CEDER, 0);
        aguardar_interrupcao();
    }
}

/* --------------------------------------------------------------------------
 * Widgets reutilizáveis
 * -------------------------------------------------------------------------- */
void widget_painel(superficie_t *s, int x, int y, int largura, int altura)
{
    tema_t *t = tema_atual();
    desenhar_retangulo_arredondado(s, x, y, largura, altura, t->raio_painel, t->superficie_alta);
    desenhar_contorno_arredondado(s, x, y, largura, altura, t->raio_painel, t->borda);
}

int widget_botao(superficie_t *s, int x, int y, int largura, int altura, const char *texto,
                 int clicado, int destacado)
{
    tema_t *t = tema_atual();
    estado_mouse_t m = mouse_estado();
    int hover = em_retangulo(m.x, m.y, x, y, largura, altura);
    cor_t fundo = destacado ? t->destaque : (clicado ? t->superficie_alta : t->superficie);
    if (hover && !destacado)
        fundo = t->superficie_alta;
    desenhar_retangulo_arredondado(s, x, y, largura, altura, t->raio_botao, fundo);
    desenhar_contorno_arredondado(s, x, y, largura, altura, t->raio_botao,
                                  hover ? t->destaque : t->borda);
    int largura_texto = medir_texto(texto, 1);
    desenhar_texto(s, x + (largura - largura_texto) / 2, y + (altura - 8) / 2, texto,
                   destacado ? COR_BRANCA : t->texto, 1);
    return clicado;
}

void widget_barra_progresso(superficie_t *s, int x, int y, int largura, int altura, int valor)
{
    tema_t *t = tema_atual();
    if (valor < 0)
        valor = 0;
    if (valor > 100)
        valor = 100;
    desenhar_retangulo_arredondado(s, x, y, largura, altura, altura / 2, t->fundo_secundario);
    if (valor > 0)
        desenhar_retangulo_arredondado(s, x, y, largura * valor / 100, altura, altura / 2,
                                      t->destaque);
}
