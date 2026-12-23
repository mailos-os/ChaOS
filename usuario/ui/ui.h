/* ==========================================================================
 * ChaOS / Mailos - Interface gráfica: janelas, eventos e widgets
 * ========================================================================== */
#ifndef CHAOS_UI_H
#define CHAOS_UI_H

#include "../tipos.h"
#include "grafico.h"
#include "tema.h"
#include "../drivers/teclado.h"

#define MAX_JANELAS 10
#define TITULO_MAX 64

/* geometria compartilhada da moldura das janelas */
#define JANELA_ALTURA_TITULO 30
#define JANELA_LARGURA_BOTAO 14
#define JANELA_MARGEM_CONTEUDO 4

typedef struct janela janela_t;

enum tipo_evento { EVENTO_TECLA, EVENTO_MOUSE_BOTAO, EVENTO_MOUSE_MOVER };

typedef struct {
    int tipo;
    int x, y; /* coordenadas locais à janela */
    evento_tecla_t tecla;
    u8 botao;
    u8 pressionado;
} evento_ui_t;

/* Interface que todo aplicativo implementa */
typedef struct aplicativo {
    const char *id;
    const char *nome;
    const char *descricao;
    int icone;
    int largura_padrao;
    int altura_padrao;
    void (*iniciar)(janela_t *j);
    void (*desenhar)(janela_t *j, superficie_t *s, int x, int y, int largura, int altura);
    void (*evento)(janela_t *j, evento_ui_t *e);
    void (*encerrar)(janela_t *j);
} aplicativo_t;

struct janela {
    int id;
    int x, y, largura, altura;
    char titulo[TITULO_MAX];
    char argumento[128];
    int visivel;
    int minimizada;
    int maximizada;
    int z;
    const aplicativo_t *app;
    void *estado;
    int x_restaurado, y_restaurado, largura_restaurada, altura_restaurada;
};

/* --- gerenciador de janelas --- */
void janela_iniciar(void);
janela_t *janela_criar(const aplicativo_t *app);
janela_t *janela_criar_com_argumento(const aplicativo_t *app, const char *argumento);
void janela_fechar(janela_t *j);
void janela_focar(janela_t *j);
janela_t *janela_focada(void);
janela_t *janela_no_ponto(int x, int y);
janela_t *janelas(void);
int janela_quantidade(void);
void janela_desenhar_todas(superficie_t *s);
void janela_enviar_evento(janela_t *j, evento_ui_t *e);
int janela_barra_titulo_em(janela_t *j, int x, int y);
int janela_botao_em(janela_t *j, int x, int y);

/* --- interface principal --- */
void ui_iniciar(void);
void ui_executar(void);
tema_t *ui_tema(void);
void ui_marcar_redesenho(void);
void notificar(const char *titulo, const char *mensagem);
void ui_alternar_tema(void);
int ui_brilho(void);
void ui_definir_brilho(int valor);
void ui_desligar(void);
void ui_reiniciar(void);
void ui_abrir_app(const aplicativo_t *app);
void ui_abrir_seletor_salvar(janela_t *origem);
janela_t *ui_janela_salvando(void);
void ui_limpar_seletor_salvar(void);
void ui_abrir_seletor_mover(const char *caminho_origem);
const char *ui_caminho_movendo(void);
void ui_limpar_seletor_mover(void);

/* --- widgets reutilizáveis --- */
void widget_painel(superficie_t *s, int x, int y, int largura, int altura);
int widget_botao(superficie_t *s, int x, int y, int largura, int altura, const char *texto,
                 int clicado, int destacado);
void widget_barra_progresso(superficie_t *s, int x, int y, int largura, int altura, int valor);

#endif
