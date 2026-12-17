#include "ceviri.h"
#include "mem.h"
#include "plat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint32_t adres; char ad[24]; char *metin; } Girdi;

static Girdi *g_tablo;
static int g_say, g_kap, g_acik;

/* UTF-8 -> yazı tiplerinin kodları: cp1254 Türkçe harfleri + Latin-1 harfleri (Fransızca, İspanyolca...).
 * cp1254'te Türkçeye ayrılmış altı kod (Ğ İ Ş ğ ı ş) dışında Latin-1 ile aynı. Diğerleri '?' */
char *ceviri_cp1254(const char *u)
{
    size_t n = strlen(u);
    char *o = (char *)malloc(n + 1), *p = o;
    const unsigned char *s = (const unsigned char *)u;
    while (*s) {
        unsigned c = *s++;
        if (c < 0x80) { *p++ = (char)c; continue; }
        unsigned cp = 0;
        if ((c & 0xE0) == 0xC0 && *s) cp = ((c & 0x1F) << 6) | (*s++ & 0x3F);
        else if ((c & 0xF0) == 0xE0 && s[0] && s[1]) { cp = ((c & 0x0F) << 12) | ((s[0] & 0x3F) << 6) | (s[1] & 0x3F); s += 2; }
        else { *p++ = '?'; continue; }
        unsigned char b;
        switch (cp) {
        case 0xC7: b = 0xC7; break; case 0xE7: b = 0xE7; break;   /* Ç ç */
        case 0x11E: b = 0xD0; break; case 0x11F: b = 0xF0; break; /* Ğ ğ */
        case 0x130: b = 0xDD; break; case 0x131: b = 0xFD; break; /* İ ı */
        case 0xD6: b = 0xD6; break; case 0xF6: b = 0xF6; break;   /* Ö ö */
        case 0x15E: b = 0xDE; break; case 0x15F: b = 0xFE; break; /* Ş ş */
        case 0xDC: b = 0xDC; break; case 0xFC: b = 0xFC; break;   /* Ü ü */
        default: b = (cp >= 0xA0 && cp <= 0xFF && cp != 0xD0 && cp != 0xDD && cp != 0xDE && cp != 0xF0 &&
                      cp != 0xFD && cp != 0xFE) ? (unsigned char)cp : '?';
        }
        *p++ = (char)b;
    }
    *p = 0;
    return o;
}

static void ekle(uint32_t adres, const char *ad, const char *utf8)
{
    if (g_say == g_kap) { g_kap = g_kap ? g_kap * 2 : 64; g_tablo = (Girdi *)realloc(g_tablo, sizeof(Girdi) * g_kap); }
    Girdi *g = &g_tablo[g_say++];
    g->adres = adres; g->ad[0] = 0;
    if (ad) { strncpy(g->ad, ad, sizeof g->ad - 1); g->ad[sizeof g->ad - 1] = 0; }
    /* "\n" kaçışını çöz */
    char *t = (char *)malloc(strlen(utf8) + 1), *q = t;
    for (const char *s = utf8; *s; s++) {
        if (s[0] == '\\' && s[1] == 'n') { *q++ = '\n'; s++; } else *q++ = *s;
    }
    *q = 0;
    g->metin = ceviri_cp1254(t);
    free(t);
}

int ceviri_yukle(void)
{
    g_acik = 0;
    FILE *f = plat_fopen_katman("METINLER.TXT", "rb");
    if (!f) return 0;
    char satir[8192];
    while (fgets(satir, sizeof satir, f)) {
        size_t n = strlen(satir);
        while (n && (satir[n - 1] == '\n' || satir[n - 1] == '\r')) satir[--n] = 0;
        char *s = satir;
        if (!strncmp(s, "\xEF\xBB\xBF", 3)) s += 3;
        if (!*s || *s == '#') continue;
        char *esit = strchr(s, '=');
        if (!esit) continue;
        *esit = 0;
        char *anahtar = s, *deger = esit + 1;
        while (*anahtar == ' ') anahtar++;
        for (char *e = esit - 1; e >= anahtar && *e == ' '; e--) *e = 0;
        if (*deger == ' ') deger++;
        if (!strncmp(anahtar, "0x", 2)) ekle((uint32_t)strtoul(anahtar, NULL, 16), NULL, deger);
        else ekle(0, anahtar, deger);
    }
    fclose(f);
    g_acik = g_say > 0;
    return g_acik;
}

int ceviri_acik(void) { return g_acik; }

const char *metin(uint32_t adres)
{
    if (g_acik)
        for (int i = 0; i < g_say; i++) if (g_tablo[i].adres == adres) return g_tablo[i].metin;
    return (const char *)DPTR(adres);
}

int32_t metin_uz(uint32_t adres, int32_t n)
{
    if (g_acik)
        for (int i = 0; i < g_say; i++) if (g_tablo[i].adres == adres) return (int32_t)strlen(g_tablo[i].metin);
    return n;
}

const char *ek_metin(const char *ad)
{
    if (g_acik)
        for (int i = 0; i < g_say; i++) if (g_tablo[i].ad[0] && !strcmp(g_tablo[i].ad, ad)) return g_tablo[i].metin;
    return NULL;
}
