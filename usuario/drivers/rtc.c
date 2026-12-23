#include "rtc.h"
#include "../lib/sys.h"

void rtc_obter(data_hora_t *dh)
{
    if (dh)
        sys1(SYS_RTC_OBTER, (u64)dh);
}

u8 rtc_segundo(void)
{
    return (u8)sys_chamar(SYS_RTC_SEGUNDO, 0, 0, 0, 0, 0);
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
