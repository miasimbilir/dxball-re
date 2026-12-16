/*
 * Ek özellik (özgünde yok): açılış ayar ekranı.
 *
 * Oyun başlamadan önce gösterilir: görüntü (tam ekran / pencere), dil (Türkçe / özgün),
 * geniş ekran yan süsü (renk bantları / yansıma / kapalı), Esc menüsü (açık / özgün).
 * Ayarlar kayıt klasöründeki ayarlar.ini'ye yazılır; oyun her açılışta onlarla başlar.
 *
 * Görünüm oyunun kendi yazı tipleriyle kurulur (mor CHISEL2, turuncu CANDY, krom THEFONT,
 * küçük SFONT); her yazı tipi kendi PCX paletiyle 32 bit renge çevrilip çizilir.
 */
#include "oyun.h"
#include "ek_baslangic.h"
#include "ek_devam.h"
#include <math.h>

/* ------------------------------------------------------------------ ayar dosyası */

void ayarlar_oku(Ayarlar *a)
{
    a->tam_ekran = 1; a->turkce = 1; a->yan = YAN_BANTLAR; a->esc = 1;
    a->crt = 0; a->ses = 10; a->muzik = 10; a->sentez = 0; a->tv_ses = 0;
    FILE *f = plat_fopen_save("settings.ini", "rb");
    if (!f) return;
    char satir[128];
    while (fgets(satir, sizeof satir, f)) {
        int v;
        if (sscanf(satir, "tam_ekran=%d", &v) == 1) a->tam_ekran = v != 0;
        else if (sscanf(satir, "turkce=%d", &v) == 1) a->turkce = v != 0;
        else if (sscanf(satir, "yan=%d", &v) == 1 && v >= 0 && v <= 2) a->yan = v;
        else if (sscanf(satir, "esc=%d", &v) == 1) a->esc = v != 0;
        else if (sscanf(satir, "crt=%d", &v) == 1) a->crt = v != 0;
        else if (sscanf(satir, "ses=%d", &v) == 1 && v >= 0 && v <= 10) a->ses = v;
        else if (sscanf(satir, "muzik=%d", &v) == 1 && v >= 0 && v <= 10) a->muzik = v;
    }
    fclose(f);
}

void ayarlar_yaz(const Ayarlar *a)
{
    FILE *f = plat_fopen_save("settings.ini", "wb");
    if (!f) return;
    fprintf(f, "# DX-Ball recomp ayarlari\ntam_ekran=%d\nturkce=%d\nyan=%d\nesc=%d\ncrt=%d\nses=%d\nmuzik=%d\n",
            a->tam_ekran, a->turkce, a->yan, a->esc, a->crt, a->ses, a->muzik);
    fclose(f);
}

#include "ek_yazi.h"

/* ------------------------------------------------------------------ ekran */

typedef struct { Yazi baslik, satir, dugme, kucuk; } YaziTakimi;

static int takim_yukle(YaziTakimi *t, const char *dizin, const uint32_t *pi, const uint32_t *pm)
{
    return yazi_yukle(&t->baslik, dizin, "CHISEL2.SBK", pi) & yazi_yukle(&t->satir, dizin, "CANDY.SBK", pi) &
           yazi_yukle(&t->dugme, dizin, "THEFONT.SBK", pm) & yazi_yukle(&t->kucuk, dizin, "SFONT.SBK", pm);
}

static void takim_bosalt(YaziTakimi *t)
{
    yazi_bosalt(&t->baslik); yazi_bosalt(&t->satir); yazi_bosalt(&t->dugme); yazi_bosalt(&t->kucuk);
}

#define AYAR_SAY 7          /* görüntü, dil, yan süs, CRT (görüntü + ses), Esc menüsü, ses, müzik */
#define SATIR_Y(i) (162 + (i) * 28)

const char *g_ses_bankasi;
#define DEGER_X 430

/* Giriş ekranındaki "copper bar"ların yatay hali: başlığın arkasında */
static void bantlar(uint32_t *buf, float t)
{
    static const float renk[5][3] = { {1, .3f, .2f}, {1, .8f, .1f}, {.2f, .9f, .3f}, {.2f, .6f, 1}, {.8f, .3f, 1} };
    for (int y = 0; y < 140; y++) {
        float kenar = y < 12 ? y / 12.f : y > 120 ? (140 - y) / 20.f : 1;
        float r = 4, g = 3, b = 14;
        for (int i = 0; i < 5; i++) {
            float c = 70 + 58 * sinf(t * (0.7f + 0.17f * i) + i * 1.3f);
            float d = (y - c) / 9.f;
            if (d > -1 && d < 1) {
                float k = 1 - d * d, p = 0.6f * k + 0.4f * k * k * k * k;
                r += 190 * renk[i][0] * p; g += 190 * renk[i][1] * p; b += 190 * renk[i][2] * p;
            }
        }
        r *= kenar; g *= kenar; b *= kenar;
        uint32_t c = 0xff000000u | (uint32_t)fminf(r, 255) << 16 | (uint32_t)fminf(g, 255) << 8 | (uint32_t)fminf(b, 255);
        for (int x = 0; x < PLAT_W; x++) buf[y * PLAT_W + x] = c;
    }
}

static const char *etiket(int i, int tr)
{
    static const char *t[AYAR_SAY] = { "GÖRÜNTÜ:", "DİL:", "YAN SÜS:", "CRT FİLTRESİ:", "ESC MENÜSÜ:", "SES:", "MÜZİK:" };
    static const char *e[AYAR_SAY] = { "DISPLAY:", "LANGUAGE:", "SIDES:", "CRT FILTER:", "ESC MENU:", "SOUND:", "MUSIC:" };
    return tr ? T(t[i]) : e[i];
}

static const char *deger(int i, const Ayarlar *a, int tr)
{
    static const char *tt[5][3] = { {"PENCERE", "TAM EKRAN"}, {"ORİJİNAL", "TÜRKÇE"},
                                    {"KAPALI", "RENK BANTLARI", "YANSIMA"}, {"KAPALI", "AÇIK"}, {"ORİJİNAL", "AÇIK"} };
    static const char *ee[5][3] = { {"WINDOW", "FULLSCREEN"}, {"ORIGINAL", "TURKISH"},
                                    {"OFF", "COPPER BARS", "AMBIENT"}, {"OFF", "ON"}, {"ORIGINAL", "ON"} };
    if (i >= 5) {                                   /* ses / müzik: 0 KAPALI, 1..10 sayı */
        static char b[2][16];
        int v = i == 5 ? a->ses : a->muzik;
        if (v == 0) return tr ? T("KAPALI") : "OFF";
        snprintf(b[i - 5], sizeof b[0], "%d", v);
        return b[i - 5];
    }
    int v = i == 0 ? a->tam_ekran : i == 1 ? a->turkce : i == 2 ? a->yan : i == 3 ? a->crt : a->esc;
    return tr ? T(tt[i][v]) : ee[i][v];
}

static void duzey_degistir(int *v, int yon)
{
    *v += yon < 0 ? -1 : 1;
    if (*v < 0) *v = 0;
    if (*v > 10) *v = 10;
}

static void degistir(Ayarlar *a, int i, int yon, int katman_var)
{
    switch (i) {
    case 0: a->tam_ekran = !a->tam_ekran; plat_set_fullscreen(a->tam_ekran); break;
    case 1: if (katman_var) a->turkce = !a->turkce; break;
    case 2: a->yan = (a->yan + (yon < 0 ? 2 : 1)) % 3; plat_set_yan_sus(a->yan); break;
    case 3: a->crt = !a->crt; plat_set_crt(a->crt); snd_tv_filtresi(a->crt); break;   /* CRT: görüntü + eski TV sesi */
    case 4: a->esc = !a->esc; break;
    case 5: duzey_degistir(&a->ses, yon); snd_ana_duzey(a->ses); break;
    case 6: duzey_degistir(&a->muzik, yon); mus_duzey(a->muzik); break;
    }
}

/* Düğmeler: kayıt varsa DEVAM ET, sonra OYUNA BAŞLA, ÇIKIŞ */
enum { DG_DEVAM, DG_BASLA, DG_CIKIS };
typedef struct { int say; int tur[3]; int y[3]; } Dugmeler;

static void dugmeleri_kur(Dugmeler *d, int devam_var)
{
    d->say = 0;
    if (devam_var) d->tur[d->say++] = DG_DEVAM;
    d->tur[d->say++] = DG_BASLA;
    d->tur[d->say++] = DG_CIKIS;
    for (int j = 0; j < d->say; j++) d->y[j] = d->say == 3 ? 384 + j * 38 : 396 + j * 42;   /* krom %80: Ü noktalarıyla ~36 px */
}

static int oge_bul(int x, int y, const Dugmeler *d)
{
    for (int i = 0; i < AYAR_SAY; i++) if (y >= SATIR_Y(i) - 20 && y <= SATIR_Y(i) + 6 && x >= 40 && x < 600) return i;
    for (int j = 0; j < d->say; j++) if (y >= d->y[j] - 28 && y <= d->y[j] + 6 && x >= 120 && x < 520) return AYAR_SAY + j;
    return -1;
}

/* Sonuç: 0 çık, 1 yeni oyun, 2 kayıttan devam */
int baslangic_ekrani(Ayarlar *a, const char *katman)
{
    snd_tv_filtresi(a->crt);                          /* CRT açıkken ses de eski TV hoparlörü */
    uint32_t pi[256], pm[256];
    if (!palet_oku("INTRO.PCX", pi) || !palet_oku("MAINMENU.PCX", pm)) return 1;   /* çizemezsek doğrudan başla */
    YaziTakimi ozgun = {0}, turkce = {0};
    if (!takim_yukle(&ozgun, plat_data_dir(), pi, pm)) { takim_bosalt(&ozgun); return 1; }
    int katman_var = katman && takim_yukle(&turkce, katman, pi, pm);
    if (!katman_var) a->turkce = 0;

    Devam dv;
    int devam_var = devam_oku(&dv);
    Dugmeler dg; dugmeleri_kur(&dg, devam_var);
    int oge_say = AYAR_SAY + dg.say;

    uint32_t *buf = (uint32_t *)malloc(sizeof(uint32_t) * PLAT_W * PLAT_H);
    int secim = AYAR_SAY, sonuc = -1, fx, fy;          /* ilk düğme seçili (devam varsa DEVAM ET) */
    plat_set_cursor(320, dg.y[0] - 12);
    plat_get_cursor(&fx, &fy);
    plat_imlec_goster(1);
    plat_set_yan_sus(a->yan); plat_set_crt(a->crt); snd_ana_duzey(a->ses); mus_duzey(a->muzik);

    while (sonuc < 0) {
        PlatEvent e;
        while (plat_poll_event(&e)) {
            int dugme = -1;
            if (e.type == PEV_QUIT) sonuc = 0;
            else if (e.type == PEV_KEYDOWN) {
                if (e.key == VK_ESCAPE) sonuc = 0;
                else if (e.key == VK_UP) secim = (secim + oge_say - 1) % oge_say;
                else if (e.key == VK_DOWN) secim = (secim + 1) % oge_say;
                else if ((e.key == VK_LEFT || e.key == VK_RIGHT) && secim < AYAR_SAY) degistir(a, secim, e.key == VK_LEFT ? -1 : 1, katman_var);
                else if (e.key == VK_RETURN || e.key == VK_SPACE) {
                    if (secim < AYAR_SAY) degistir(a, secim, 1, katman_var);
                    else dugme = dg.tur[secim - AYAR_SAY];
                }
            } else if (e.type == PEV_MOUSEDOWN && e.button == 1) {
                int x, y; plat_get_cursor(&x, &y);
                int i = oge_bul(x, y, &dg);
                if (i >= 0 && i < AYAR_SAY) { secim = i; degistir(a, i, x < DEGER_X ? -1 : 1, katman_var); }
                else if (i >= AYAR_SAY) dugme = dg.tur[i - AYAR_SAY];
            }
            if (dugme == DG_DEVAM) sonuc = 2;
            else if (dugme == DG_BASLA) sonuc = 1;
            else if (dugme == DG_CIKIS) sonuc = 0;
        }
        int x, y; plat_get_cursor(&x, &y);
        if (x != fx || y != fy) { int i = oge_bul(x, y, &dg); if (i >= 0) secim = i; fx = x; fy = y; }
        a->tam_ekran = plat_is_fullscreen();          /* Alt+Enter / F11 ile değişmiş olabilir */

        int tr = a->turkce;
        const YaziTakimi *k = tr ? &turkce : &ozgun;
        memset(buf, 0, sizeof(uint32_t) * PLAT_W * PLAT_H);
        bantlar(buf, (float)plat_ticks_ms() / 1000.f);
        yaz_orta(&k->baslik, buf, 320, 92, "DX-BALL", RENK_NORMAL);
        yaz_orta(&k->satir, buf, 320, 132, tr ? T("AYARLAR") : "SETTINGS", RENK_NORMAL);
        for (int i = 0; i < AYAR_SAY; i++) {
            int kip = i == secim ? RENK_PARLAK : RENK_NORMAL;
            if ((i == 1 && !katman_var)) kip = RENK_SOLUK;
            yaz(&k->satir, buf, 60, SATIR_Y(i), etiket(i, tr), kip);
            if (i == 1) {   /* dilin hemen yanında piksel bayrak, oklar dışta: "< TÜRKÇE [bayrak] >" */
                char sol[96]; snprintf(sol, sizeof sol, "< %s", deger(i, a, tr));
                int ws = genislik(&k->satir, sol), wsag = genislik(&k->satir, ">");
                int bosluk = 8, w = ws + bosluk + 22 + bosluk + wsag;
                int x0 = DEGER_X - w / 2;
                yaz(&k->satir, buf, x0, SATIR_Y(i), sol, kip);
                if (a->turkce) bayrak_ciz(buf, x0 + ws + bosluk, SATIR_Y(i) - 15);
                else bayrak_abd_ciz(buf, x0 + ws + bosluk, SATIR_Y(i) - 15);
                yaz(&k->satir, buf, x0 + ws + bosluk + 22 + bosluk, SATIR_Y(i), ">", kip);
            } else {
                char v[96]; snprintf(v, sizeof v, "< %s >", deger(i, a, tr));
                yaz_orta(&k->satir, buf, DEGER_X, SATIR_Y(i), v, kip);
            }
        }
        for (int j = 0; j < dg.say; j++) {
            char m[64];
            const char *ad;
            if (dg.tur[j] == DG_DEVAM) {
                snprintf(m, sizeof m, tr ? T("DEVAM ET - BÖLÜM %d") : "CONTINUE - LEVEL %d", dv.bolum + 1);
                ad = m;
            } else if (dg.tur[j] == DG_BASLA) ad = tr ? T("OYUNA BAŞLA") : "START GAME";
            else ad = tr ? T("ÇIKIŞ") : "QUIT";
            yaz_orta_olcekli(&k->dugme, buf, 320, dg.y[j], ad, secim == AYAR_SAY + j ? RENK_ALTIN : RENK_NORMAL, DUGME_OLCEK);
        }
        /* imza (kullanıcı isteği): Türkçede recomp + çeviri, orijinalde yalnız recomp */
        yaz(&k->kucuk, buf, 6, 474, tr ? T("Recomp & Çeviri: MiAsimBilir") : "Recomp: MiAsimBilir", RENK_NORMAL);
        const char *ip = tr ? T("Fare ya da yön tuşları, Enter") : "Mouse or arrow keys, Enter";
        yaz(&k->kucuk, buf, 634 - genislik(&k->kucuk, ip), 474, ip, RENK_NORMAL);
        plat_present_rgb(buf);
    }

    plat_imlec_goster(0);
    free(buf);
    takim_bosalt(&ozgun); takim_bosalt(&turkce);
    return sonuc;
}
