/*
 * Ek: oyunun .SBK yazı tiplerini 32 bit renge çevirip çizen ortak yardımcılar
 * (açılış ekranı ve Esc menüsü kullanır). Alan örneklemeli yumuşak küçültme içerir.
 */
#include "oyun.h"
#include "ek_yazi.h"
#include <math.h>

/* ------------------------------------------------------------------ yazı tipleri */


int palet_oku(const char *ad, uint32_t pal[256])
{
    FILE *f = plat_fopen_dizin(plat_data_dir(), ad, "rb");
    if (!f) return 0;
    uint8_t p[769];
    fseek(f, -769, SEEK_END);
    int ok = fread(p, 1, 769, f) == 769 && p[0] == 0x0C;
    fclose(f);
    for (int i = 0; ok && i < 256; i++) pal[i] = 0xff000000u | p[1 + 3 * i] << 16 | p[2 + 3 * i] << 8 | p[3 + 3 * i];
    return ok;
}

void yazi_bosalt(Yazi *y)
{
    for (int i = 0; i < y->n; i++) free(y->g[i].px);
    free(y->g); y->g = NULL; y->n = 0;
}

int yazi_yukle(Yazi *y, const char *dizin, const char *ad, const uint32_t pal[256])
{
    FILE *f = plat_fopen_dizin(dizin, ad, "rb");
    if (!f) return 0;
    int32_t n = 0;
    if (fread(&n, 4, 1, f) != 1 || n <= 0 || n > 255) { fclose(f); return 0; }
    y->g = (Glif *)calloc((size_t)n, sizeof(Glif)); y->n = 0;
    for (int i = 0; i < n; i++) {
        int32_t w, h, alt; uint8_t ck;
        if (fread(&w, 4, 1, f) != 1 || fread(&h, 4, 1, f) != 1 || fread(&ck, 1, 1, f) != 1 || fread(&alt, 4, 1, f) != 1) break;
        if (w <= 0 || h <= 0 || w > 256 || h > 256) break;
        uint8_t *ham = (uint8_t *)malloc((size_t)w * h);
        if (fread(ham, 1, (size_t)w * h, f) != (size_t)w * h) { free(ham); break; }
        Glif *g = &y->g[y->n++];
        g->w = w; g->h = h; g->alt = alt; g->ck = ck;
        g->px = (uint32_t *)malloc(sizeof(uint32_t) * w * h);
        for (int yy = 0; yy < h; yy++)            /* satırlar dosyada alttan üste */
            for (int xx = 0; xx < w; xx++) {
                uint8_t v = ham[(h - 1 - yy) * w + xx];
                g->px[yy * w + xx] = v ? pal[v] : 0;
            }
        free(ham);
    }
    fclose(f);
    return y->n > 0;
}

const Glif *glif(const Yazi *y, uint8_t c)
{
    for (int i = 0; i < y->n; i++) if (y->g[i].ck == c && c) return &y->g[i];
    return NULL;
}

int genislik(const Yazi *y, const char *s)
{
    int w = 0;
    for (; *s; s++) {
        const Glif *g = glif(y, (uint8_t)*s);
        w += g ? g->w + 1 : (y->n ? y->g[0].w / 2 : 8);   /* oyundaki gibi: boşluk ilk glifin yarısı, aralık 1 */
    }
    return w;
}


uint32_t renk_donustur(uint32_t c, int kip)
{
    uint32_t r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
    uint32_t m = r > g ? (r > b ? r : b) : (g > b ? g : b);
    switch (kip) {
    case RENK_ALTIN:  return 0xff000000u | m << 16 | (m * 200 / 255) << 8 | (m * 60 / 255);
    case RENK_PARLAK: r = r + (255 - r) / 2; g = g + (255 - g) / 2; b = b + (255 - b) / 3; break;
    case RENK_SOLUK:  r = r * 2 / 5; g = g * 2 / 5; b = b * 2 / 5; break;
    default: return c;
    }
    return 0xff000000u | r << 16 | g << 8 | b;
}

void yaz(const Yazi *y, uint32_t *buf, int x, int taban, const char *s, int kip)
{
    for (; *s; s++) {
        const Glif *g = glif(y, (uint8_t)*s);
        if (!g) { x += y->n ? y->g[0].w / 2 : 8; continue; }
        int ust = taban - g->h - g->alt;
        for (int yy = 0; yy < g->h; yy++) {
            int Y = ust + yy;
            if (Y < 0 || Y >= PLAT_H) continue;
            for (int xx = 0; xx < g->w; xx++) {
                int X = x + xx;
                uint32_t c = g->px[yy * g->w + xx];
                if (c && X >= 0 && X < PLAT_W) buf[Y * PLAT_W + X] = renk_donustur(c, kip);
            }
        }
        x += g->w + 1;
    }
}

void yaz_orta(const Yazi *y, uint32_t *buf, int x, int taban, const char *s, int kip)
{
    yaz(y, buf, x - genislik(y, s) / 2, taban, s, kip);
}

/* Küçültülmüş yazı: her hedef piksel, kaynaktaki alanın ortalamasıdır (alan örnekleme);
 * saydamlık kenarlarda kısmi olur, böylece küçük krom yazı kaba değil yumuşak görünür. */
int genislik_olcekli(const Yazi *y, const char *s, float o)
{
    float w = 0;
    for (; *s; s++) {
        const Glif *g = glif(y, (uint8_t)*s);
        w += g ? (g->w + 1) * o : (y->n ? y->g[0].w / 2 : 8) * o;
    }
    return (int)(w + 0.5f);
}

void yaz_olcekli(const Yazi *y, uint32_t *buf, int x0, int taban, const char *s, int kip, float o)
{
    float x = (float)x0;
    for (; *s; s++) {
        const Glif *g = glif(y, (uint8_t)*s);
        if (!g) { x += (y->n ? y->g[0].w / 2 : 8) * o; continue; }
        int dw = (int)(g->w * o + 0.999f), dh = (int)(g->h * o + 0.999f);
        int ust = taban - (int)((g->h + g->alt) * o + 0.5f);
        for (int yy = 0; yy < dh; yy++) {
            int Y = ust + yy;
            if (Y < 0 || Y >= PLAT_H) continue;
            float sy0 = yy / o, sy1 = (yy + 1) / o;
            for (int xx = 0; xx < dw; xx++) {
                int X = (int)x + xx;
                if (X < 0 || X >= PLAT_W) continue;
                float sx0 = xx / o, sx1 = (xx + 1) / o;
                float r = 0, gg = 0, b = 0, kap = 0, top = 0;
                for (int sy = (int)sy0; sy < (int)ceilf(sy1) && sy < g->h; sy++)
                    for (int sx = (int)sx0; sx < (int)ceilf(sx1) && sx < g->w; sx++) {
                        float ay = fminf((float)(sy + 1), sy1) - fmaxf((float)sy, sy0), ax = fminf((float)(sx + 1), sx1) - fmaxf((float)sx, sx0);
                        float a = ax * ay;
                        if (a <= 0) continue;
                        top += a;
                        uint32_t c = g->px[sy * g->w + sx];
                        if (!c) continue;
                        c = renk_donustur(c, kip);
                        r += ((c >> 16) & 255) * a; gg += ((c >> 8) & 255) * a; b += (c & 255) * a; kap += a;
                    }
                if (kap <= 0 || top <= 0) continue;
                float alfa = kap / top;
                uint32_t d = buf[Y * PLAT_W + X];
                float dr = (float)((d >> 16) & 255), dg = (float)((d >> 8) & 255), db = (float)(d & 255);
                uint32_t R = (uint32_t)(dr + (r / kap - dr) * alfa), G = (uint32_t)(dg + (gg / kap - dg) * alfa), B = (uint32_t)(db + (b / kap - db) * alfa);
                buf[Y * PLAT_W + X] = 0xff000000u | R << 16 | G << 8 | B;
            }
        }
        x += (g->w + 1) * o;
    }
}

void yaz_orta_olcekli(const Yazi *y, uint32_t *buf, int x, int taban, const char *s, int kip, float o)
{
    yaz_olcekli(y, buf, x - genislik_olcekli(y, s, o) / 2, taban, s, kip, o);
}

/* Türk bayrağı, oyunun piksel tarzında (22x15): yukarıdan aşağı koyulaşan kırmızı,
 * 1 px koyu kenar, piksel ay-yıldız. Turuncu yazı tipinin 16 px harf boyuna uyar. */
void bayrak_ciz(uint32_t *buf, int x0, int y0)
{
    const int W = 22, H = 15;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            int X = x0 + x, Y = y0 + y;
            if (X < 0 || X >= PLAT_W || Y < 0 || Y >= PLAT_H) continue;
            uint32_t c;
            if (x == 0 || y == 0 || x == W - 1 || y == H - 1) c = 0xff3a0000u;           /* kenar */
            else {
                /* ay: dış daire - sağa kaydırılmış iç daire (kalın hilal) */
                float ax = x - 7.5f, ay = y - 7.0f, bx = x - 9.0f, by = y - 7.0f;
                int ay_yildiz = (ax * ax + ay * ay <= 5.2f * 5.2f) && !(bx * bx + by * by <= 4.1f * 4.1f);
                /* beş köşeli yıldız, 5x5 piksel */
                static const char *YILDIZ[5] = { "..#..", ".###.", "#####", ".###.", ".#.#." };
                int sx = x - 12, sy = y - 5;
                int yildiz = sx >= 0 && sx < 5 && sy >= 0 && sy < 5 && YILDIZ[sy][sx] == '#';
                if (ay_yildiz || yildiz) {
                    uint32_t b = y < 7 ? 0xffffffffu : 0xffe8e8e8u;                    /* beyaz, altı hafif gölgeli */
                    c = b;
                } else {
                    int r = 236 - y * 7;                                                  /* kırmızı geçiş */
                    c = 0xff000000u | (uint32_t)r << 16 | (uint32_t)(18 - y) << 8 | (uint32_t)(24 - y);
                }
            }
            buf[Y * PLAT_W + X] = c;
        }
}

/* ABD bayrağı (orijinal dil), aynı piksel tarzında (22x15): iç 20x13'te her satır bir çizgi
 * (7 kırmızı, 6 beyaz), sol üstte 9x7 lacivert köşe ve satranç düzeninde beyaz yıldız noktaları. */
void bayrak_abd_ciz(uint32_t *buf, int x0, int y0)
{
    const int W = 22, H = 15;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            int X = x0 + x, Y = y0 + y;
            if (X < 0 || X >= PLAT_W || Y < 0 || Y >= PLAT_H) continue;
            uint32_t c;
            int koyu = y * 6;                                                        /* yukarıdan aşağı hafif koyulaşma */
            if (x == 0 || y == 0 || x == W - 1 || y == H - 1) c = 0xff1a1020u;      /* kenar */
            else if (x <= 9 && y <= 7) {
                if ((x % 2 == 0) && (y % 2 == 0)) c = 0xffe8e8f0u;                  /* yıldız noktası */
                else c = 0xff000000u | (uint32_t)(40 - y * 2) << 16 | (uint32_t)(44 - y * 2) << 8 | (uint32_t)(140 - koyu);
            } else if ((y - 1) % 2 == 0)
                c = 0xff000000u | (uint32_t)(214 - koyu) << 16 | (uint32_t)(28) << 8 | (uint32_t)(40);   /* kırmızı */
            else
                c = 0xff000000u | (uint32_t)(240 - koyu) << 16 | (uint32_t)(240 - koyu) << 8 | (uint32_t)(240 - koyu); /* beyaz */
            buf[Y * PLAT_W + X] = c;
        }
}


/* Kanada bayrağı, aynı piksel tarzında (22x15): iki yanda kırmızı şerit (5 px), ortada beyaz
 * alan ve 9x9 piksel kırmızı akçaağaç yaprağı. */
/* Fransa: dikey mavi-beyaz-kırmızı */
void bayrak_fransa_ciz(uint32_t *buf, int x0, int y0)
{
    const int W = 22, H = 15;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            int X = x0 + x, Y = y0 + y;
            if (X < 0 || X >= PLAT_W || Y < 0 || Y >= PLAT_H) continue;
            buf[Y * PLAT_W + X] = x < 7 ? 0xff0055a4u : x < 15 ? 0xffffffffu : 0xffef4135u;
        }
}

/* İspanya: kırmızı-sarı-kırmızı (1:2:1), armasız sade sürüm */
void bayrak_ispanya_ciz(uint32_t *buf, int x0, int y0)
{
    const int W = 22, H = 15;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            int X = x0 + x, Y = y0 + y;
            if (X < 0 || X >= PLAT_W || Y < 0 || Y >= PLAT_H) continue;
            buf[Y * PLAT_W + X] = (y < 4 || y >= 11) ? 0xffc60b1eu : 0xffffc400u;
        }
}

void bayrak_kanada_ciz(uint32_t *buf, int x0, int y0)
{
    static const char *YAPRAK[9] = {
        "....#....",
        ".#.###.#.",
        ".#######.",
        "..#####..",
        "#########",
        ".#######.",
        "..#####..",
        "....#....",
        "....#....",
    };
    const int W = 22, H = 15;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            int X = x0 + x, Y = y0 + y;
            if (X < 0 || X >= PLAT_W || Y < 0 || Y >= PLAT_H) continue;
            uint32_t c;
            int koyu = y * 6;
            uint32_t kirmizi = 0xff000000u | (uint32_t)(224 - koyu) << 16 | 0x1c << 8 | 0x24;
            uint32_t beyaz = 0xff000000u | (uint32_t)(242 - koyu) << 16 | (uint32_t)(242 - koyu) << 8 | (uint32_t)(242 - koyu);
            if (x == 0 || y == 0 || x == W - 1 || y == H - 1) c = 0xff3a0000u;   /* kenar */
            else if (x <= 5 || x >= 16) c = kirmizi;
            else {
                int lx = x - 6, ly = y - 3;
                c = (lx >= 0 && lx < 9 && ly >= 0 && ly < 9 && YAPRAK[ly][lx] == '#') ? kirmizi : beyaz;
            }
            buf[Y * PLAT_W + X] = c;
        }
}

/* UTF-8 sabitleri cp1254'e (yazı tiplerinin kodlarına) çevirir; döngüsel tampon */
const char *T(const char *u)
{
    static char tam[8][160]; static int k;
    char *m = ceviri_cp1254(u);
    char *o = tam[k = (k + 1) % 8];
    snprintf(o, sizeof tam[0], "%s", m);
    free(m);
    return o;
}

