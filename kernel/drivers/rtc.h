/* ==========================================================================
 * ChaOS / Mailos - Relógio de tempo real (RTC/CMOS)
 * ========================================================================== */
#ifndef CHAOS_RTC_H
#define CHAOS_RTC_H

#include "../tipos.h"

typedef struct {
    u8 segundo;
    u8 minuto;
    u8 hora;
    u8 dia;
    u8 mes;
    u8 dia_semana; /* 1 = domingo ... 7 = sábado (formato CMOS) */
    u16 ano;
} data_hora_t;

void rtc_obter(data_hora_t *dh);
u8 rtc_segundo(void);
const char *rtc_nome_mes(u8 mes);
const char *rtc_nome_dia_semana(u8 dia_semana);
int rtc_dias_no_mes(u8 mes, u16 ano);

#endif
