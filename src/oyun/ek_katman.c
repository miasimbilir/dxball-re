/* Çeviri katmanlarının (tr, fr, es) kurulumu: pakete oyundan türeyen dosya konmaz (bkz. araclar/katman_fark.py). */
#include "ek_katman.h"
#include "mem.h"
#include "plat.h"
#include "katman_fark.h"
#include "katman_fark_fr.h"
#include "katman_fark_es.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char *dosya_oku(FILE *f, size_t *n)
{
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); long b = ftell(f); fseek(f, 0, SEEK_SET);
    unsigned char *d = b > 0 ? (unsigned char *)malloc((size_t)b) : NULL;
    if (d && fread(d, 1, (size_t)b, f) != (size_t)b) { free(d); d = NULL; }
    fclose(f);
    *n = d ? (size_t)b : 0;
    return d;
}

static uint32_t u32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

static void hex(const unsigned char *h, char out[65]) { for (int i = 0; i < 32; i++) sprintf(out + 2 * i, "%02x", h[i]); }

static int uygula(const unsigned char *src, size_t n, const unsigned char *t, unsigned char *dst, size_t dn)
{
    size_t o = 0;
    for (;;) {
        unsigned op = *t++;
        if (op == 0) return o == dn;
        if (op == 1) {
            uint32_t k = u32(t); unsigned L = t[4] | t[5] << 8; t += 6;
            if (k + L > n || o + L > dn) return 0;
            memcpy(dst + o, src + k, L); o += L;
        } else if (op == 2) {
            unsigned L = t[0] | t[1] << 8; t += 2;
            if (o + L > dn) return 0;
            memcpy(dst + o, t, L); t += L; o += L;
        } else return 0;
    }
}

/* klasörde ad dosyası var ve SHA'sı tutuyor mu */
static int hazir_mi(const char *dizin, const char *ad, const char *sha)
{
    size_t n; unsigned char *d = dosya_oku(plat_fopen_dizin(dizin, ad, "rb"), &n);
    if (!d) return 0;
    char h[65]; mem_sha256_hex(d, n, h); free(d);
    return !strcmp(h, sha);
}

static int kopyala(const char *kaynak_dizin, const char *hedef_dizin, const char *ad)
{
    size_t n; unsigned char *d = dosya_oku(plat_fopen_dizin(kaynak_dizin, ad, "rb"), &n);
    if (!d) return 0;
    char yol[1200]; snprintf(yol, sizeof yol, "%s/%s", hedef_dizin, ad);
    FILE *f = fopen(yol, "wb");
    int ok = f && fwrite(d, 1, n, f) == n;
    if (f) fclose(f);
    free(d);
    return ok;
}

const char *katman_hazirla(const char *dil, const char *paket_katman, const char *oyun_dizini)
{
    static char hedefler[4][1100]; static int sira;
    char *hedef = hedefler[sira++ % 4];
    const unsigned char *p = !strcmp(dil, "fr") ? KATMAN_FARK_FR : !strcmp(dil, "es") ? KATMAN_FARK_ES : KATMAN_FARK;
    int sayi = *p++;

    /* 1) paketteki klasör tam mı (proje düzeni: ceviri/veri hazır dosyalarla) */
    {
        const unsigned char *q = p; int tam = 1;
        for (int i = 0; i < sayi && tam; i++) {
            char ad[64]; int al = *q++; memcpy(ad, q, al); ad[al] = 0; q += al;
            char sha[65]; q += 4; hex(q, sha); q += 32;
            int ks = *q++;
            for (int k = 0; k < ks; k++) { q += 4 + 32; q += 4 + u32(q); }
            if (!hazir_mi(paket_katman, ad, sha)) tam = 0;
        }
        if (tam) return paket_katman;
    }

    /* 2) kayıt klasöründe dilin kodu ("tr", "fr", "es") altına kur */
    const char *kd = plat_kayit_dizini();
    if (!kd) return NULL;
    snprintf(hedef, sizeof hedefler[0], "%s%s", kd, dil);
    SDL_CreateDirectory(hedef);
    if (!kopyala(paket_katman, hedef, "METINLER.TXT")) return NULL;

    int eksik = 0;
    for (int i = 0; i < sayi; i++) {
        char ad[64]; int al = *p++; memcpy(ad, p, al); ad[al] = 0; p += al;
        size_t dn = u32(p); p += 4;
        char sha[65]; hex(p, sha); p += 32;
        int ks = *p++;
        int kuruldu = hazir_mi(hedef, ad, sha);
        size_t sn = 0; unsigned char *src = kuruldu ? NULL : dosya_oku(plat_fopen_dizin(oyun_dizini, ad, "rb"), &sn);
        char ssha[65] = "";
        if (src) mem_sha256_hex(src, sn, ssha);
        for (int k = 0; k < ks; k++) {
            size_t kboy = u32(p); char ksha[65]; hex(p + 4, ksha); p += 36;
            size_t tboy = u32(p); const unsigned char *tablo = p + 4; p += 4 + tboy;
            if (kuruldu || !src || sn != kboy || strcmp(ssha, ksha)) continue;
            unsigned char *dst = (unsigned char *)malloc(dn);
            char dsha[65];
            if (dst && uygula(src, sn, tablo, dst, dn)) {
                mem_sha256_hex(dst, dn, dsha);
                if (!strcmp(dsha, sha)) {
                    char yol[1200]; snprintf(yol, sizeof yol, "%s/%s", hedef, ad);
                    FILE *f = fopen(yol, "wb");
                    if (f) { kuruldu = fwrite(dst, 1, dn, f) == dn; fclose(f); }
                }
            }
            free(dst);
        }
        free(src);
        if (!kuruldu) { eksik++; fprintf(stderr, "DX-Ball: %s katmanı: %s kurulamadı (oyun dosyası tanınmadı)\n", dil, ad); }
    }
    /* Eksik dosya olsa da katman kullanılır: o dosya için oyunun özgünü görünür (Türkçe harfler eksik kalabilir). */
    (void)eksik;
    return hedef;
}
