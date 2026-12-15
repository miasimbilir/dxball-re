#include "ek_giris_bayrak.h"
#include "ek_yazi.h"
#include "plat.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct { int tur; int32_t x, y; } Bayrak;
static Bayrak   g_b[4];
static int      g_n;
static uint32_t g_kap[PLAT_W * PLAT_H];
static int      g_acik;
static int      g_tepe;        /* giriş boyunca görülen en parlak paletin toplamı */

void giris_bayrak_temizle(void) { g_n = 0; g_tepe = 0; }

void giris_bayrak_ekle(int tur, int32_t x, int32_t y)
{
    if (g_n < 4) { g_b[g_n].tur = tur; g_b[g_n].x = x; g_b[g_n].y = y; g_n++; }
}

void giris_bayrak_kare(int giris_ekraninda)
{
    if (getenv("DXB_BAYRAK_IZ")) { static int son = -1; if (son != giris_ekraninda) { fprintf(stderr, "[bayrak] giris=%d n=%d acik=%d\n", giris_ekraninda, g_n, g_acik); son = giris_ekraninda; } }
    if (!giris_ekraninda || !g_n) {
        if (g_acik) { plat_set_overlay32(NULL); g_acik = 0; }
        return;
    }
    /* palet parlaklığı: solma sırasında bütün renkler birlikte kararır; döngü toplamı değiştirmez */
    uint8_t pal[256 * 4];
    plat_get_palette(0, 256, pal);
    int top = 0;
    for (int i = 0; i < 256; i++) top += pal[4 * i] + pal[4 * i + 1] + pal[4 * i + 2];
    if (top > g_tepe) g_tepe = top;
    uint32_t a = g_tepe ? (uint32_t)(255.0 * top / g_tepe) : 0;
    if (a > 255) a = 255;

    memset(g_kap, 0, sizeof g_kap);
    for (int i = 0; i < g_n; i++) {
        int x = g_b[i].x + 8, y = g_b[i].y - 16;   /* yazının y'si satırın altı; 15 px bayrak harflerle hizalı */
        if (g_b[i].tur == BAYRAK_ABD) bayrak_abd_ciz(g_kap, x, y);
        else if (g_b[i].tur == BAYRAK_KANADA) bayrak_kanada_ciz(g_kap, x, y);
        else bayrak_ciz(g_kap, x, y);
    }
    if (a < 255)
        for (int k = 0; k < PLAT_W * PLAT_H; k++)
            if (g_kap[k]) g_kap[k] = (g_kap[k] & 0x00ffffffu) | (a << 24);
    plat_set_overlay32(a ? g_kap : NULL);
    g_acik = 1;
}
