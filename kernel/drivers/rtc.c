/* ==========================================================================
 * ChaOS / Mailos - Relógio de tempo real (RTC/CMOS)
 * ========================================================================== */
#include "rtc.h"
#include "../io.h"

#define PORTA_CMOS 0x70
#define DADOS_CMOS 0x71

static u8 ler_cmos(u8 registro)
{
    saida_porta8(PORTA_CMOS, registro);
    return entrada_porta8(DADOS_CMOS);
}

static int atualizando(void)
{
    return ler_cmos(0x0A) & 0x80;
}

void rtc_obter(data_hora_t *dh)
{
    while (atualizando())
        ;

    u8 segundo = ler_cmos(0x00);
    u8 minuto = ler_cmos(0x02);
    u8 hora = ler_cmos(0x04);
    u8 dia = ler_cmos(0x07);
    u8 mes = ler_cmos(0x08);
    u8 ano = ler_cmos(0x09);
    u8 dia_semana = ler_cmos(0x06);
    u8 seculo = ler_cmos(0x32); /* alguns firmwares não preenchem */
    u8 status_b = ler_cmos(0x0B);

    if (!(status_b & 0x04)) {
        /* formato BCD */
        segundo = (u8)((segundo & 0x0F) + ((segundo >> 4) * 10));
        minuto = (u8)((minuto & 0x0F) + ((minuto >> 4) * 10));
        hora = (u8)(((hora & 0x0F) + (((hora >> 4) & 0x07) * 10)) | (hora & 0x80));
        dia = (u8)((dia & 0x0F) + ((dia >> 4) * 10));
        mes = (u8)((mes & 0x0F) + ((mes >> 4) * 10));
        ano = (u8)((ano & 0x0F) + ((ano >> 4) * 10));
        if (seculo)
            seculo = (u8)((seculo & 0x0F) + ((seculo >> 4) * 10));
    }

    if (!(status_b & 0x02) && (hora & 0x80))
        hora = (u8)(((hora & 0x7F) + 12) % 24);

    dh->segundo = segundo;
    dh->minuto = minuto;
    dh->hora = (u8)(hora & 0x7F);
    dh->dia = dia;
    dh->mes = mes;
    dh->dia_semana = dia_semana;
    if (seculo)
        dh->ano = (u16)(seculo * 100 + ano);
    else
        dh->ano = (u16)(ano < 70 ? 2000 + ano : 1900 + ano);
}

/* Leitura leve: só o segundo atual. Usada pelo laço principal da interface
 * para perceber mudanças de segundo sem pagar 9 leituras de CMOS por volta. */
u8 rtc_segundo(void)
{
    while (atualizando())
        ;
    u8 segundo = ler_cmos(0x00);
    u8 status_b = ler_cmos(0x0B);
    if (!(status_b & 0x04)) /* formato BCD */
        segundo = (u8)((segundo & 0x0F) + ((segundo >> 4) * 10));
    return segundo;
}

static const char *const meses[] = {
    "janeiro", "fevereiro", "março", "abril", "maio", "junho",
    "julho", "agosto", "setembro", "outubro", "novembro", "dezembro",
};

static const char *const dias_semana[] = {
    "domingo", "segunda-feira", "terça-feira", "quarta-feira",
    "quinta-feira", "sexta-feira", "sábado",
};

const char *rtc_nome_mes(u8 mes)
{
    if (mes < 1 || mes > 12)
        return "?";
    return meses[mes - 1];
}

const char *rtc_nome_dia_semana(u8 dia_semana)
{
    if (dia_semana < 1 || dia_semana > 7)
        return "?";
    return dias_semana[dia_semana - 1];
}

int rtc_dias_no_mes(u8 mes, u16 ano)
{
    static const int dias[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (mes < 1 || mes > 12)
        return 30;
    if (mes == 2 && ((ano % 4 == 0 && ano % 100 != 0) || ano % 400 == 0))
        return 29;
    return dias[mes - 1];
}
