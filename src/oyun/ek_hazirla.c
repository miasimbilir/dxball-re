/* RecompLauncher hazırlık adımı:  dxball --prepare --game=<yol>   (ayrıca --identify --game=<yol>)
 *
 * Oyuncunun DX-Ball kopyasından oyun dosyalarını {data}/game altına kopyalar. Kabul edilen girdiler:
 *   - DX-Ball'un kurulu olduğu klasör (DXBALL.EXE ve veri dosyaları; alt klasörlerde de aranır)
 *   - bunu içeren .zip (ör. 1.07'nin kurulu hâli)
 *   - DX-Ball 1.09'un resmî kurulum paketi dxball19.exe (Wise) ya da onu içeren .zip:
 *     paket ÇALIŞTIRILMAZ, içindeki sıkıştırılmış dosyalar tabloyla (wise_tablo.h) açılır.
 * Yazdığı tek yer {data}: RECOMPLAUNCHER_DATA ya da programın yanındaki recompdata klasörü.
 * Çıktı (RecompLauncher sözleşmesi): "progress <0..1> <ileti>", hata "wrong-input game <neden>";
 * çıkış kodu 0 tamam, 3 yanlış girdi, 4 yazma hatası. */
#include "ek_hazirla.h"
#include "mem.h"
#include "wise_tablo.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ------------------------------------------------------------ gereken oyun dosyaları */
static const char *GEREKEN[] = {
    "DXBALL.EXE", "12FLIGHT.MDS", "ACKER-GS.MDS", "BRAIN.MDS", "ETHNO_PA.MDS", "FREEBEE.MDS", "GMFIGARO.MDS",
    "BIGBOLT.PCX", "HIGHSCOR.PCX", "INTRO.PCX", "MAINMENU.PCX", "MBBKGRND.PCX",
    "CANDY.SBK", "CHISEL2.SBK", "MAINMENU.SBK", "MBALL2.SBK", "SFONT.SBK", "SYSFONT.SBK", "THEFONT.SBK",
    "DEFAULT.BDS",
    "AO-LASER.WAV", "BANG.WAV", "BASSDRUM.WAV", "BOING.WAV", "BYEBALL.WAV", "EFFECT.WAV", "EFFECT2.WAV",
    "FANFARE.WAV", "GLASS.WAV", "GUNFIRE.WAV", "HUMM.WAV", "ORCHBLAS.WAV", "ORCHESTR.WAV", "PADEXPLO.WAV",
    "PEOW!.WAV", "RICOCHET.WAV", "SAUCER.WAV", "SWEEPDOW.WAV", "SWORDSWI.WAV", "TANK.WAV", "THUDCLAP.WAV",
    "VOLTAGE.WAV", "WHINE.WAV", "WOWPULSE.WAV", "XPLOSHOR.WAV", "XPLOSHT1.WAV",
};
static const char *ISTEGE_BAGLI[] = { "SCORE.DAT", "README.TXT" };
#define GEREKEN_SAY ((int)(sizeof GEREKEN / sizeof GEREKEN[0]))
#define ISTEGE_SAY  ((int)(sizeof ISTEGE_BAGLI / sizeof ISTEGE_BAGLI[0]))

typedef struct { char ad[16]; unsigned char *veri; size_t boy; } Dosya;
static Dosya g_d[GEREKEN_SAY + ISTEGE_SAY];

static int ad_sira(const char *ad)
{
    for (int i = 0; i < GEREKEN_SAY; i++) if (!SDL_strcasecmp(ad, GEREKEN[i])) return i;
    for (int i = 0; i < ISTEGE_SAY; i++) if (!SDL_strcasecmp(ad, ISTEGE_BAGLI[i])) return GEREKEN_SAY + i;
    return -1;
}

static void dosyalari_bosalt(void)
{
    for (int i = 0; i < GEREKEN_SAY + ISTEGE_SAY; i++) { free(g_d[i].veri); g_d[i].veri = NULL; g_d[i].boy = 0; }
}

static void koy(const char *ad, unsigned char *veri, size_t boy)
{
    int i = ad_sira(ad);
    if (i < 0 || g_d[i].veri) { free(veri); return; }
    SDL_strlcpy(g_d[i].ad, i < GEREKEN_SAY ? GEREKEN[i] : ISTEGE_BAGLI[i - GEREKEN_SAY], sizeof g_d[i].ad);
    g_d[i].veri = veri; g_d[i].boy = boy;
}

static void ilerleme(double o, const char *m) { printf("progress %.2f %s\n", o, m); fflush(stdout); }

/* ------------------------------------------------------------ CRC32 */
static uint32_t crc32_hesap(const unsigned char *p, size_t n)
{
    static uint32_t t[256]; static int hazir;
    if (!hazir) {
        for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; t[i] = c; }
        hazir = 1;
    }
    uint32_t c = 0xffffffffu;
    for (size_t i = 0; i < n; i++) c = t[(c ^ p[i]) & 255] ^ (c >> 8);
    return c ^ 0xffffffffu;
}

/* ------------------------------------------------------------ ham deflate açıcı (RFC 1951) */
typedef struct {
    const unsigned char *g; size_t gn, gi;  /* girdi */
    uint32_t bit; int bitn;
    unsigned char *c; size_t cn, ci;        /* çıktı (boyu biliniyor) */
    int hata;
} Ac;

static int bit_al(Ac *a, int n)
{
    while (a->bitn < n) {
        if (a->gi >= a->gn) { a->hata = 1; return 0; }
        a->bit |= (uint32_t)a->g[a->gi++] << a->bitn; a->bitn += 8;
    }
    int v = (int)(a->bit & ((1u << n) - 1));
    a->bit >>= n; a->bitn -= n;
    return v;
}

typedef struct { short say[16]; short sembol[320]; } Huff;

static int huff_kur(Huff *h, const short *uz, int n)
{
    short ofs[16];
    memset(h->say, 0, sizeof h->say);
    for (int i = 0; i < n; i++) h->say[uz[i]]++;
    h->say[0] = 0;
    int kalan = 1;
    for (int b = 1; b < 16; b++) { kalan <<= 1; kalan -= h->say[b]; if (kalan < 0) return -1; }
    ofs[1] = 0;
    for (int b = 1; b < 15; b++) ofs[b + 1] = ofs[b] + h->say[b];
    for (int i = 0; i < n; i++) if (uz[i]) h->sembol[ofs[uz[i]]++] = (short)i;
    return kalan;
}

static int coz(Ac *a, const Huff *h)
{
    int kod = 0, ilk = 0, idx = 0;
    for (int b = 1; b < 16; b++) {
        kod |= bit_al(a, 1);
        if (a->hata) return -1;
        int say = h->say[b];
        if (kod - say < ilk) return h->sembol[idx + (kod - ilk)];
        idx += say; ilk += say; ilk <<= 1; kod <<= 1;
    }
    a->hata = 1;
    return -1;
}

static const short UZ_TAB[29] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
static const short UZ_EK[29]  = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
static const short UZK_TAB[30] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
static const short UZK_EK[30]  = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};

static int blok_coz(Ac *a, const Huff *uzh, const Huff *uzkh)
{
    for (;;) {
        int s = coz(a, uzh);
        if (s < 0) return -1;
        if (s < 256) { if (a->ci >= a->cn) return -1; a->c[a->ci++] = (unsigned char)s; }
        else if (s == 256) return 0;
        else {
            s -= 257; if (s >= 29) return -1;
            int uz = UZ_TAB[s] + bit_al(a, UZ_EK[s]);
            int d = coz(a, uzkh); if (d < 0 || d >= 30) return -1;
            size_t uzk = (size_t)UZK_TAB[d] + (size_t)bit_al(a, UZK_EK[d]);
            if (a->hata || uzk > a->ci || a->ci + (size_t)uz > a->cn) return -1;
            for (int k = 0; k < uz; k++, a->ci++) a->c[a->ci] = a->c[a->ci - uzk];
        }
    }
}

/* g'deki ham deflate akışını c'ye (tam cn bayt) açar; tamam 0. tuketilen: girdiden kullanılan bayt */
static int inflate_ham(const unsigned char *g, size_t gn, unsigned char *c, size_t cn, size_t *tuketilen)
{
    Ac a = { g, gn, 0, 0, 0, c, cn, 0, 0 };
    int son;
    do {
        son = bit_al(&a, 1);
        int tur = bit_al(&a, 2);
        if (a.hata) return -1;
        if (tur == 0) {
            a.bit = 0; a.bitn = 0;
            if (a.gi + 4 > a.gn) return -1;
            unsigned n = a.g[a.gi] | a.g[a.gi + 1] << 8, nn = a.g[a.gi + 2] | a.g[a.gi + 3] << 8;
            a.gi += 4;
            if (n != (~nn & 0xffff) || a.gi + n > a.gn || a.ci + n > a.cn) return -1;
            memcpy(a.c + a.ci, a.g + a.gi, n); a.gi += n; a.ci += n;
        } else if (tur == 1) {
            static Huff su, sk; static int hazir;
            if (!hazir) {
                short uz[288];
                for (int i = 0; i < 144; i++) uz[i] = 8;
                for (int i = 144; i < 256; i++) uz[i] = 9;
                for (int i = 256; i < 280; i++) uz[i] = 7;
                for (int i = 280; i < 288; i++) uz[i] = 8;
                huff_kur(&su, uz, 288);
                for (int i = 0; i < 30; i++) uz[i] = 5;
                huff_kur(&sk, uz, 30);
                hazir = 1;
            }
            if (blok_coz(&a, &su, &sk)) return -1;
        } else if (tur == 2) {
            static const short SIRA[19] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
            int nuz = bit_al(&a, 5) + 257, nuzk = bit_al(&a, 5) + 1, nkod = bit_al(&a, 4) + 4;
            if (a.hata || nuz > 286 || nuzk > 30) return -1;
            short uz[320] = {0};
            for (int i = 0; i < nkod; i++) uz[SIRA[i]] = (short)bit_al(&a, 3);
            Huff kh, uzh, uzkh;
            if (huff_kur(&kh, uz, 19) != 0) return -1;
            int i = 0;
            while (i < nuz + nuzk) {
                int s = coz(&a, &kh);
                if (s < 0) return -1;
                if (s < 16) uz[i++] = (short)s;
                else {
                    int tekrar, deger = 0;
                    if (s == 16) { if (i == 0) return -1; deger = uz[i - 1]; tekrar = 3 + bit_al(&a, 2); }
                    else if (s == 17) tekrar = 3 + bit_al(&a, 3);
                    else tekrar = 11 + bit_al(&a, 7);
                    if (i + tekrar > nuz + nuzk) return -1;
                    while (tekrar--) uz[i++] = (short)deger;
                }
            }
            short uzk[30];
            memcpy(uzk, uz + nuz, sizeof(short) * (size_t)nuzk);
            int r1 = huff_kur(&uzh, uz, nuz);
            if (r1 < 0) return -1;
            if (huff_kur(&uzkh, uzk, nuzk) < 0) return -1;
            if (blok_coz(&a, &uzh, &uzkh)) return -1;
        } else return -1;
        if (a.hata) return -1;
    } while (!son);
    if (tuketilen) *tuketilen = a.gi;
    return a.ci == a.cn ? 0 : -1;
}

/* ------------------------------------------------------------ dosya yardımcıları */
static unsigned char *hepsini_oku(const char *yol, size_t *n)
{
    size_t boy = 0;
    void *d = SDL_LoadFile(yol, &boy);
    if (!d) return NULL;
    unsigned char *k = (unsigned char *)malloc(boy ? boy : 1);
    if (k) memcpy(k, d, boy);
    SDL_free(d);
    *n = boy;
    return k;
}

static const char *son_ad(const char *yol)
{
    const char *a = strrchr(yol, '/'), *b = strrchr(yol, '\\');
    const char *s = a > b ? a : b;
    return s ? s + 1 : yol;
}

static int uzanti(const char *yol, const char *u)
{
    size_t n = strlen(yol), k = strlen(u);
    return n > k && !SDL_strcasecmp(yol + n - k, u);
}

/* ------------------------------------------------------------ Wise kurulum paketi (dxball19.exe) */
static int wise_mi(const unsigned char *d, size_t n)
{
    if (n != WISE_BOY) return 0;
    char h[65]; mem_sha256_hex(d, n, h);
    return !strcmp(h, WISE_SHA);
}

static int wise_ac(const unsigned char *d, size_t n)
{
    for (size_t i = 0; i < sizeof WISE_DOSYALAR / sizeof WISE_DOSYALAR[0]; i++) {
        const WiseDosya *w = &WISE_DOSYALAR[i];
        if (ad_sira(w->ad) < 0) continue;                      /* UNWISE.EXE vb. gerekmez */
        unsigned char *c = (unsigned char *)malloc(w->boy);
        if (!c || w->ofs >= n || inflate_ham(d + w->ofs, n - w->ofs, c, w->boy, NULL) || crc32_hesap(c, w->boy) != w->crc) {
            free(c); return -1;
        }
        koy(w->ad, c, w->boy);
    }
    return 0;
}

/* ------------------------------------------------------------ zip */
static uint32_t le32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static unsigned le16(const unsigned char *p) { return p[0] | p[1] << 8; }

typedef struct { char yol[260]; size_t ofs, cboy, boy; unsigned yontem; uint32_t crc; } ZipGiris;

static int zip_listele(const unsigned char *d, size_t n, ZipGiris **liste)
{
    if (n < 22) return -1;
    size_t e = n - 22, alt = n > 65557 ? n - 65557 : 0;
    for (;;) { if (le32(d + e) == 0x06054b50u) break; if (e == alt) return -1; e--; }
    unsigned say = le16(d + e + 10);
    size_t cd = le32(d + e + 16);
    ZipGiris *l = (ZipGiris *)calloc(say ? say : 1, sizeof *l);
    int k = 0;
    for (unsigned i = 0; i < say; i++) {
        if (cd + 46 > n || le32(d + cd) != 0x02014b50u) break;
        unsigned an = le16(d + cd + 28), en = le16(d + cd + 30), yn = le16(d + cd + 32);
        ZipGiris *z = &l[k];
        z->yontem = le16(d + cd + 10); z->crc = le32(d + cd + 16);
        z->cboy = le32(d + cd + 20); z->boy = le32(d + cd + 24);
        size_t lh = le32(d + cd + 42);
        size_t m = an < sizeof z->yol - 1 ? an : sizeof z->yol - 1;
        memcpy(z->yol, d + cd + 46, m); z->yol[m] = 0;
        if (lh + 30 <= n && le32(d + lh) == 0x04034b50u) { z->ofs = lh + 30 + le16(d + lh + 26) + le16(d + lh + 28); k++; }
        cd += 46 + an + en + yn;
    }
    *liste = l;
    return k;
}

static unsigned char *zip_cikar(const unsigned char *d, size_t n, const ZipGiris *z)
{
    if (z->ofs + z->cboy > n || z->boy > (64u << 20)) return NULL;
    unsigned char *c = (unsigned char *)malloc(z->boy ? z->boy : 1);
    if (!c) return NULL;
    int ok = 0;
    if (z->yontem == 0 && z->cboy == z->boy) { memcpy(c, d + z->ofs, z->boy); ok = 1; }
    else if (z->yontem == 8) ok = inflate_ham(d + z->ofs, z->cboy, c, z->boy, NULL) == 0;
    if (!ok || crc32_hesap(c, z->boy) != z->crc) { free(c); return NULL; }
    return c;
}

static int zip_ac(const unsigned char *d, size_t n)
{
    ZipGiris *l = NULL;
    int say = zip_listele(d, n, &l);
    if (say < 0) { free(l); return -1; }
    /* DXBALL.EXE'nin bulunduğu klasör kök sayılır; yoksa içinde kurulum paketi aranır */
    char kok[260] = ""; int bulundu = 0;
    for (int i = 0; i < say && !bulundu; i++) {
        if (SDL_strcasecmp(son_ad(l[i].yol), "DXBALL.EXE")) continue;
        size_t m = (size_t)(son_ad(l[i].yol) - l[i].yol);
        memcpy(kok, l[i].yol, m); kok[m] = 0; bulundu = 1;
    }
    int sonuc = -1;
    if (bulundu) {
        size_t kn = strlen(kok);
        for (int i = 0; i < say; i++) {
            if (SDL_strncasecmp(l[i].yol, kok, kn) || strchr(l[i].yol + kn, '/') || ad_sira(l[i].yol + kn) < 0) continue;
            unsigned char *c = zip_cikar(d, n, &l[i]);
            if (c) koy(l[i].yol + kn, c, l[i].boy);
        }
        sonuc = 0;
    } else {
        for (int i = 0; i < say && sonuc; i++) {
            if (!uzanti(l[i].yol, ".exe") || l[i].boy != WISE_BOY) continue;
            unsigned char *c = zip_cikar(d, n, &l[i]);
            if (c && wise_mi(c, l[i].boy)) sonuc = wise_ac(c, l[i].boy);
            free(c);
        }
    }
    free(l);
    return sonuc;
}

/* ------------------------------------------------------------ klasör */
static void birlestir(char *o, size_t n, const char *dizin, const char *ad)
{
    size_t k = strlen(dizin);
    int ayirici = k && (dizin[k - 1] == '/' || dizin[k - 1] == '\\');
    SDL_snprintf(o, n, ayirici ? "%s%s" : "%s/%s", dizin, ad);
}

typedef struct { char yol[1024]; int bulundu; int derinlik; } KlasorAra;

static SDL_EnumerationResult SDLCALL exe_ara_cb(void *ud, const char *dizin, const char *ad)
{
    KlasorAra *k = (KlasorAra *)ud;
    char tam[1024];
    birlestir(tam, sizeof tam, dizin, ad);
    if (!SDL_strcasecmp(ad, "DXBALL.EXE")) {
        size_t n; unsigned char *d = hepsini_oku(tam, &n);
        if (d && mem_exe_surum_bul(d, n)) { SDL_strlcpy(k->yol, dizin, sizeof k->yol); k->bulundu = 1; free(d); return SDL_ENUM_SUCCESS; }
        free(d);
    }
    SDL_PathInfo bi;
    if (k->derinlik < 3 && SDL_GetPathInfo(tam, &bi) && bi.type == SDL_PATHTYPE_DIRECTORY) {
        k->derinlik++;
        SDL_EnumerateDirectory(tam, exe_ara_cb, k);
        k->derinlik--;
        if (k->bulundu) return SDL_ENUM_SUCCESS;
    }
    return SDL_ENUM_CONTINUE;
}

static SDL_EnumerationResult SDLCALL klasor_topla_cb(void *ud, const char *dizin, const char *ad)
{
    (void)ud;
    if (ad_sira(ad) < 0) return SDL_ENUM_CONTINUE;
    char tam[1024]; size_t n;
    birlestir(tam, sizeof tam, dizin, ad);
    unsigned char *d = hepsini_oku(tam, &n);
    if (d) koy(ad, d, n);
    return SDL_ENUM_CONTINUE;
}

static int klasor_ac(const char *yol)
{
    KlasorAra k = { "", 0, 0 };
    SDL_EnumerateDirectory(yol, exe_ara_cb, &k);
    if (!k.bulundu) {   /* klasörde kurulum paketi olabilir */
        return -2;
    }
    SDL_EnumerateDirectory(k.yol, klasor_topla_cb, NULL);
    return 0;
}

/* ------------------------------------------------------------ {data} */
const char *veri_dizini(void)
{
    static char v[1024]; static int bakildi;
    if (bakildi) return v[0] ? v : NULL;
    bakildi = 1;
    const char *e = SDL_getenv("RECOMPLAUNCHER_DATA");
    if (e && *e) { SDL_strlcpy(v, e, sizeof v); }
    else {
        const char *b = SDL_GetBasePath();
        SDL_snprintf(v, sizeof v, "%srecompdata", b ? b : "");
        SDL_PathInfo bi;
        if (!SDL_GetPathInfo(v, &bi) || bi.type != SDL_PATHTYPE_DIRECTORY) v[0] = 0;
    }
    size_t n = strlen(v);
    while (n && (v[n - 1] == '/' || v[n - 1] == '\\')) v[--n] = 0;
    return v[0] ? v : NULL;
}

/* {data}/saves (0.1.0'daki Türkçe adlı {data}/kayit varsa taşınır) */
const char *veri_kayit_dizini(void)
{
    static char k[1100];
    const char *v = veri_dizini();
    if (!v) return NULL;
    SDL_snprintf(k, sizeof k, "%s/saves", v);
    char eski[1100]; SDL_snprintf(eski, sizeof eski, "%s/kayit", v);
    if (SDL_GetPathInfo(eski, NULL) && !SDL_GetPathInfo(k, NULL)) SDL_RenamePath(eski, k);
    return k;
}

/* ------------------------------------------------------------ girdi okuma */
/* girdiyi oku: tamam 0, -1 tanınmadı (neden'e yazılır) */
static int girdi_oku(const char *yol, char *neden, size_t nn)
{
    dosyalari_bosalt();
    SDL_PathInfo bi;
    if (!yol || !SDL_GetPathInfo(yol, &bi)) { SDL_snprintf(neden, nn, "Choose your DX-Ball folder, its .zip, or dxball19.exe."); return -1; }
    int r = -1;
    if (bi.type == SDL_PATHTYPE_DIRECTORY) {
        r = klasor_ac(yol);
        if (r == -2) {   /* klasörde dxball19.exe var mı */
            char p[1100]; SDL_snprintf(p, sizeof p, "%s/dxball19.exe", yol);
            size_t n; unsigned char *d = hepsini_oku(p, &n);
            r = d && wise_mi(d, n) ? wise_ac(d, n) : -1;
            free(d);
        }
    } else {
        size_t n; unsigned char *d = hepsini_oku(yol, &n);
        if (!d) { SDL_snprintf(neden, nn, "Can't read %s.", son_ad(yol)); return -1; }
        if (wise_mi(d, n)) r = wise_ac(d, n);
        else if (n > 4 && le32(d) == 0x04034b50u) r = zip_ac(d, n);
        else if (!SDL_strcasecmp(son_ad(yol), "DXBALL.EXE")) {   /* oyunun exe'si seçildiyse klasörü al */
            char k[1024]; size_t m = (size_t)(son_ad(yol) - yol);
            if (m >= sizeof k) m = sizeof k - 1;
            memcpy(k, yol, m); k[m] = 0;
            r = klasor_ac(m ? k : ".");
        }
        free(d);
    }
    const char *surum = g_d[0].veri ? mem_exe_surum_bul(g_d[0].veri, g_d[0].boy) : NULL;
    if (r != 0 || !surum) {
        if (g_d[0].veri && !surum) SDL_snprintf(neden, nn, "This DXBALL.EXE is not a supported version (1.07 or 1.09 needed).");
        else SDL_snprintf(neden, nn, "No DX-Ball 1.07 or 1.09 found there. Choose the game folder, its .zip, or dxball19.exe.");
        return -1;
    }
    for (int i = 0; i < GEREKEN_SAY; i++)
        if (!g_d[i].veri) { SDL_snprintf(neden, nn, "Your copy is missing %s.", GEREKEN[i]); return -1; }
    SDL_snprintf(neden, nn, "DX-Ball %s", surum);
    return 0;
}

static int yaz(const char *dizin, const Dosya *f)
{
    char p[1100]; SDL_snprintf(p, sizeof p, "%s/%s", dizin, f->ad);
    FILE *o = fopen(p, "wb");
    if (!o) return -1;
    int ok = fwrite(f->veri, 1, f->boy, o) == f->boy;
    return fclose(o) == 0 && ok ? 0 : -1;
}

static int arg_deger(int argc, char **argv, const char *ad, const char **deger)
{
    size_t n = strlen(ad);
    for (int i = 1; i < argc; i++)
        if (!strncmp(argv[i], ad, n) && argv[i][n] == '=') { *deger = argv[i] + n + 1; return 1; }
    return 0;
}

static int var(int argc, char **argv, const char *ad)
{
    for (int i = 1; i < argc; i++) if (!strcmp(argv[i], ad)) return 1;
    return 0;
}

int hazirla_komut(int argc, char **argv)
{
    int hazirla = var(argc, argv, "--prepare"), tani = var(argc, argv, "--identify");
    if (!hazirla && !tani) return -1;
    const char *oyun = NULL;
    arg_deger(argc, argv, "--game", &oyun);
    char neden[256];

    if (tani) {
        if (girdi_oku(oyun, neden, sizeof neden)) { printf("wrong-input game %s\n", neden); dosyalari_bosalt(); return 3; }
        printf("identified game %s\n", neden);
        dosyalari_bosalt();
        return 0;
    }

    const char *v = veri_dizini();
    char vbuf[1024];
    if (!v) {   /* launcher dışında: programın yanında recompdata oluştur */
        const char *b = SDL_GetBasePath();
        SDL_snprintf(vbuf, sizeof vbuf, "%srecompdata", b ? b : "");
        SDL_CreateDirectory(vbuf);
        v = vbuf;
    }
    char oyun_dizin[1100], gecici[1100];
    SDL_snprintf(oyun_dizin, sizeof oyun_dizin, "%s/game", v);
    if (!oyun) {
        char p[1200]; SDL_snprintf(p, sizeof p, "%s/DXBALL.EXE", oyun_dizin);
        size_t n; unsigned char *d = hepsini_oku(p, &n);
        int hazir = d && mem_exe_surum_bul(d, n);
        free(d);
        if (hazir) { ilerleme(1, "Already built"); return 0; }
        printf("wrong-input game Choose your DX-Ball folder, its .zip, or dxball19.exe.\n");
        return 3;
    }
    ilerleme(0.05, "Reading your copy");
    if (girdi_oku(oyun, neden, sizeof neden)) { printf("wrong-input game %s\n", neden); dosyalari_bosalt(); return 3; }
    ilerleme(0.5, neden);

    /* önce geçici klasöre, sonra yerine: yarım kalan hazırlık eski kurulumu bozmasın */
    SDL_snprintf(gecici, sizeof gecici, "%s/game.tmp", v);
    SDL_CreateDirectory(gecici);
    for (int i = 0; i < GEREKEN_SAY + ISTEGE_SAY; i++) {
        if (!g_d[i].veri) continue;
        if (yaz(gecici, &g_d[i])) {
            printf("Could not write to %s\n", gecici);
            dosyalari_bosalt();
            return 4;
        }
        ilerleme(0.5 + 0.45 * (i + 1) / (GEREKEN_SAY + ISTEGE_SAY), g_d[i].ad);
    }
    dosyalari_bosalt();
    /* eski game klasörünü kaldır (yalnız bizim yazdığımız dosyalar), yenisini yerine koy */
    for (int i = 0; i < GEREKEN_SAY + ISTEGE_SAY; i++) {
        char p[1200];
        SDL_snprintf(p, sizeof p, "%s/%s", oyun_dizin, i < GEREKEN_SAY ? GEREKEN[i] : ISTEGE_BAGLI[i - GEREKEN_SAY]);
        SDL_RemovePath(p);
    }
    SDL_RemovePath(oyun_dizin);
    /* Yeni yazılmış exe'yi virüs tarayıcısı kısa süre açık tutabilir: klasör adı değiştirme
     * bir süre reddedilir (RecompLauncher'da görüldü). Birkaç saniye dene, olmazsa dosya dosya kopyala. */
    int tasindi = 0;
    for (int d = 0; d < 40 && !tasindi; d++) { tasindi = SDL_RenamePath(gecici, oyun_dizin); if (!tasindi) SDL_Delay(100); }
    if (!tasindi) {
        SDL_CreateDirectory(oyun_dizin);
        for (int i = 0; i < GEREKEN_SAY + ISTEGE_SAY; i++) {
            const char *ad = i < GEREKEN_SAY ? GEREKEN[i] : ISTEGE_BAGLI[i - GEREKEN_SAY];
            char k[1200], h[1200];
            SDL_snprintf(k, sizeof k, "%s/%s", gecici, ad);
            SDL_snprintf(h, sizeof h, "%s/%s", oyun_dizin, ad);
            if (!SDL_GetPathInfo(k, NULL)) continue;
            if (!SDL_CopyFile(k, h)) { printf("Could not write to %s (%s)\n", oyun_dizin, SDL_GetError()); return 4; }
            SDL_RemovePath(k);
        }
        SDL_RemovePath(gecici);
    }
    ilerleme(1, "Ready");
    return 0;
}
