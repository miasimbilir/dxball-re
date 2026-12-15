/* Ek özellik: oyun sırasında Esc ile duraklatma menüsü (bkz. ek_esc_menu.c) */
#ifndef DXB_EK_ESC_MENU_H
#define DXB_EK_ESC_MENU_H
#include "plat.h"

void esc_menu_etkin(int e);              /* 0: özgün Esc davranışı (--ozgun-esc) */
int  esc_menu_acik(void);
int  esc_menu_ac(void);                  /* 1: menü açıldı (Esc yutuldu) */
int  esc_menu_olay(const PlatEvent *ev); /* 1: olay menüde işlendi */
void esc_menu_kare(void);                /* her kare: fare seçimi, çizim */

#endif
