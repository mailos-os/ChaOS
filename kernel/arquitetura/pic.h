/* ==========================================================================
 * ChaOS / Mailos - Controlador PIC 8259
 * ========================================================================== */
#ifndef CHAOS_PIC_H
#define CHAOS_PIC_H

#include "../tipos.h"

void pic_remapear(void);
void pic_mascarar(u8 irq);
void pic_desmascarar(u8 irq);
void pic_confirmar(u8 irq);

#endif
