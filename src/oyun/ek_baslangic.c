/*
 * Ek özellik (özgünde yok): açılış ayar ekranı.
 *
 * Oyun başlamadan önce gösterilir: görüntü (tam ekran / pencere), dil (özgün İngilizce, Türkçe, Fransızca, İspanyolca),
 * geniş ekran yan süsü (renk bantları / yansıma / kapalı), Esc menüsü (açık / özgün).
 * Ayarlar kayıt klasöründeki ayarlar.ini'ye yazılır; oyun her açılışta onlarla başlar.
 *
 * Görünüm oyunun kendi yazı tipleriyle kurulur (mor CHISEL2, turuncu CANDY, krom THEFONT,
 * küçük SFONT); her yazı tipi kendi PCX paletiyle 32 bit renge çevrilip çizilir.
 */
#include "oyun.h"
#include "ek_baslangic.h"
#include "ek_devam.h"
#include "ek_boards.h"
#include <SDL3/SDL.h>
#include <math.h>

/* ------------------------------------------------------------------ ayar dosyası */

const char *const DIL_KOD[DIL_SAY] = { "en", "tr", "fr", "es" };

/* İşletim sisteminin tercih ettiği diller sırayla denenir; desteklenen ilk dil seçilir, hiçbiri yoksa özgün İngilizce. */
static int sistem_dili(void)
{
    int n = 0, dil = DIL_EN;
    SDL_Locale **l = SDL_GetPreferredLocales(&n);
    for (int i = 0; l && i < n; i++) {
        int k;
        for (k = 0; k < DIL_SAY; k++)
            if (l[i]->language && !SDL_strncasecmp(l[i]->language, DIL_KOD[k], 2)) break;
        if (k < DIL_SAY) { dil = k; break; }
    }
    SDL_free(l);
    return dil;
}

void ayarlar_oku(Ayarlar *a)
{
    a->tam_ekran = 1; a->dil = sistem_dili(); a->dil_oto = 1; a->yan = YAN_BANTLAR; a->esc = 1;
    a->crt = 0; a->ses = 10; a->muzik = 10; a->sentez = 0; a->tv_ses = 0;
    a->boards[0] = 0; a->light = 0;
    FILE *f = plat_fopen_save("settings.ini", "rb");
    if (!f) return;
    char satir[128];
    while (fgets(satir, sizeof satir, f)) {
        int v;
        if (sscanf(satir, "tam_ekran=%d", &v) == 1) a->tam_ekran = v != 0;
        else if (sscanf(satir, "turkce=%d", &v) == 1) { a->dil = v ? DIL_TR : DIL_EN; a->dil_oto = 0; }   /* 0.1.1 ve öncesi */
        else if (!strncmp(satir, "dil=auto", 8)) { a->dil = sistem_dili(); a->dil_oto = 1; }
        else if (!strncmp(satir, "dil=", 4)) {
            for (int k = 0; k < DIL_SAY; k++)
                if (!strncmp(satir + 4, DIL_KOD[k], 2)) { a->dil = k; a->dil_oto = 0; }
        }
        else if (!strncmp(satir, "boards=", 7)) {
            satir[strcspn(satir, "\r\n")] = 0;
            snprintf(a->boards, sizeof a->boards, "%.63s", satir + 7);
        }
        else if (sscanf(satir, "light=%d", &v) == 1) a->light = v != 0;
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
    fprintf(f, "# DX-Ball recomp ayarlari\ntam_ekran=%d\ndil=%s\nyan=%d\nesc=%d\ncrt=%d\nses=%d\nmuzik=%d\nboards=%s\nlight=%d\n",
            a->tam_ekran, a->dil_oto ? "auto" : DIL_KOD[a->dil], a->yan, a->esc, a->crt, a->ses, a->muzik, a->boards, a->light);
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

/* satırlar: görüntü, dil, bölüm paketi, yan süs, CRT (görüntü + ses), top ışığı, Esc menüsü, ses, müzik */
enum { A_GORUNTU, A_DIL, A_BOLUM, A_YAN, A_CRT, A_ISIK, A_ESC, A_SES, A_MUZIK, AYAR_SAY };
#define SATIR_Y(i) (155 + (i) * 24)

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

/* Açılış ekranının metinleri, dil başına (UTF-8; yazı tipi koduna T() çevirir) */
typedef struct {
    const char *etiket[AYAR_SAY];
    const char *pencere[2], *dil, *yan[3], *crt[2], *esc[2], *kapali, *ozgun_bolum, *bolum_ipucu;
    const char *ayarlar, *devam, *basla, *cikis, *imza, *ipucu;
} Metinler;

static const Metinler M[DIL_SAY] = {
    {   { "DISPLAY:", "LANGUAGE:", "BOARDS:", "SIDES:", "CRT FILTER:", "BALL LIGHT:", "ESC MENU:", "SOUND:", "MUSIC:" },
        { "WINDOW", "FULLSCREEN" }, "ENGLISH", { "OFF", "COPPER BARS", "AMBIENT" }, { "OFF", "ON" }, { "ORIGINAL", "ON" }, "OFF", "ORIGINAL", "Your own .bds files go in saves/boards",
        "SETTINGS", "CONTINUE - LEVEL %d", "START GAME", "QUIT", "Recomp: MiAsimBilir", "Mouse or arrow keys, Enter" },
    {   { "GÖRÜNTÜ:", "DİL:", "BÖLÜMLER:", "YAN SÜS:", "CRT FİLTRESİ:", "TOP IŞIĞI:", "ESC MENÜSÜ:", "SES:", "MÜZİK:" },
        { "PENCERE", "TAM EKRAN" }, "TÜRKÇE", { "KAPALI", "RENK BANTLARI", "YANSIMA" }, { "KAPALI", "AÇIK" }, { "ORİJİNAL", "AÇIK" }, "KAPALI", "ORİJİNAL", "Kendi .bds dosyaların: saves/boards klasörü",
        "AYARLAR", "DEVAM ET - BÖLÜM %d", "OYUNA BAŞLA", "ÇIKIŞ", "Recomp & Çeviri: MiAsimBilir", "Fare ya da yön tuşları, Enter" },
    {   { "AFFICHAGE :", "LANGUE :", "TABLEAUX :", "BORDURES :", "FILTRE CRT :", "LUMIÈRE :", "MENU ÉCHAP :", "SON :", "MUSIQUE :" },
        { "FENÊTRE", "PLEIN ÉCRAN" }, "FRANÇAIS", { "AUCUNE", "BANDES COPPER", "REFLET" }, { "NON", "OUI" }, { "ORIGINAL", "ACTIVÉ" }, "COUPÉ", "ORIGINAUX", "Vos fichiers .bds : dossier saves/boards",
        "RÉGLAGES", "CONTINUER - NIVEAU %d", "COMMENCER", "QUITTER", "Recomp et traduction : MiAsimBilir", "Souris ou flèches, Entrée" },
    {   { "PANTALLA:", "IDIOMA:", "TABLEROS:", "BORDES:", "FILTRO CRT:", "LUZ:", "MENÚ ESC:", "SONIDO:", "MÚSICA:" },
        { "VENTANA", "PANTALLA COMPLETA" }, "ESPAÑOL", { "NO", "BANDAS COPPER", "REFLEJO" }, { "NO", "SÍ" }, { "ORIGINAL", "ACTIVADO" }, "APAGADO", "ORIGINALES", "Tus archivos .bds: carpeta saves/boards",
        "AJUSTES", "CONTINUAR - NIVEL %d", "EMPEZAR", "SALIR", "Recomp y traducción: MiAsimBilir", "Ratón o flechas, Intro" },
};

/* İngilizce metinler olduğu gibi (özgün yazı tipi), ötekiler yazı tipi koduna çevrilir */
static const char *M_(int dil, const char *u) { return dil == DIL_EN ? u : T(u); }

static const char *etiket(int i, int dil) { return M_(dil, M[dil].etiket[i]); }

static const char *deger(int i, const Ayarlar *a, int dil)
{
    const Metinler *m = &M[dil];
    if (i == A_SES || i == A_MUZIK) {                                   /* ses / müzik: 0 KAPALI, 1..10 sayı */
        static char b[2][16];
        int s = i == A_MUZIK, v = s ? a->muzik : a->ses;
        if (v == 0) return M_(dil, m->kapali);
        snprintf(b[s], sizeof b[0], "%d", v);
        return b[s];
    }
    switch (i) {
    case A_GORUNTU: return M_(dil, m->pencere[a->tam_ekran]);
    case A_DIL: return M_(dil, m->dil);
    case A_BOLUM: return boards_find(a->boards) >= 0 ? boards_label(a->boards) : M_(dil, m->ozgun_bolum);
    case A_YAN: return M_(dil, m->yan[a->yan]);
    case A_CRT: return M_(dil, m->crt[a->crt]);
    case A_ISIK: return M_(dil, m->crt[a->light]);
    default: return M_(dil, m->esc[a->esc]);
    }
}

static void dil_bayragi(uint32_t *buf, int dil, int x, int y)
{
    if (dil == DIL_TR) bayrak_ciz(buf, x, y);
    else if (dil == DIL_FR) bayrak_fransa_ciz(buf, x, y);
    else if (dil == DIL_ES) bayrak_ispanya_ciz(buf, x, y);
    else bayrak_abd_ciz(buf, x, y);
}

static void duzey_degistir(int *v, int yon)
{
    *v += yon < 0 ? -1 : 1;
    if (*v < 0) *v = 0;
    if (*v > 10) *v = 10;
}

static void degistir(Ayarlar *a, int i, int yon, const int *dil_var)
{
    switch (i) {
    case A_GORUNTU: a->tam_ekran = !a->tam_ekran; plat_set_fullscreen(a->tam_ekran); break;
    case A_DIL:   /* kurulabilen diller arasında döner; oyuncu seçince sistem dili artık izlenmez */
        a->dil_oto = 0;
        for (int k = 0; k < DIL_SAY; k++) {
            a->dil = (a->dil + (yon < 0 ? DIL_SAY - 1 : 1)) % DIL_SAY;
            if (dil_var[a->dil]) break;
        }
        break;
    case A_BOLUM: {   /* özgün bölümler, sonra bulunan paketler */
        int n = boards_count() + 1, k = (boards_find(a->boards) + 1 + (yon < 0 ? n - 1 : 1)) % n;
        snprintf(a->boards, sizeof a->boards, "%s", boards_name(k - 1));
        break;
    }
    case A_YAN: a->yan = (a->yan + (yon < 0 ? 2 : 1)) % 3; plat_set_yan_sus(a->yan); break;
    case A_CRT: a->crt = !a->crt; plat_set_crt(a->crt); snd_tv_filtresi(a->crt); break;   /* CRT: görüntü + eski TV sesi */
    case A_ISIK: a->light = !a->light; break;
    case A_ESC: a->esc = !a->esc; break;
    case A_SES: duzey_degistir(&a->ses, yon); snd_ana_duzey(a->ses); break;
    case A_MUZIK: duzey_degistir(&a->muzik, yon); mus_duzey(a->muzik); break;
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
    for (int i = 0; i < AYAR_SAY; i++) if (y >= SATIR_Y(i) - 18 && y <= SATIR_Y(i) + 5 && x >= 40 && x < 600) return i;
    for (int j = 0; j < d->say; j++) if (y >= d->y[j] - 28 && y <= d->y[j] + 6 && x >= 120 && x < 520) return AYAR_SAY + j;
    return -1;
}

/* Sonuç: 0 çık, 1 yeni oyun, 2 kayıttan devam */
int baslangic_ekrani(Ayarlar *a, const char *const katman[DIL_SAY])
{
    snd_tv_filtresi(a->crt);                          /* CRT açıkken ses de eski TV hoparlörü */
    uint32_t pi[256], pm[256];
    if (!palet_oku("INTRO.PCX", pi) || !palet_oku("MAINMENU.PCX", pm)) return 1;   /* çizemezsek doğrudan başla */
    YaziTakimi ozgun = {0}, takim[DIL_SAY] = {{0}};
    if (!takim_yukle(&ozgun, plat_data_dir(), pi, pm)) { takim_bosalt(&ozgun); return 1; }
    int dil_var[DIL_SAY] = { 1 }, katman_var = 0;
    for (int k = 1; k < DIL_SAY; k++) {
        dil_var[k] = katman[k] && takim_yukle(&takim[k], katman[k], pi, pm);
        katman_var |= dil_var[k];
    }
    if (a->dil < 0 || a->dil >= DIL_SAY || !dil_var[a->dil]) a->dil = DIL_EN;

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
        while (sonuc < 0 && plat_poll_event(&e)) {
            int dugme = -1;
            if (e.type == PEV_QUIT) sonuc = 0;
            else if (e.type == PEV_KEYDOWN) {
                if (e.key == VK_ESCAPE) sonuc = 0;
                else if (e.key == VK_UP) secim = (secim + oge_say - 1) % oge_say;
                else if (e.key == VK_DOWN) secim = (secim + 1) % oge_say;
                else if ((e.key == VK_LEFT || e.key == VK_RIGHT) && secim < AYAR_SAY) degistir(a, secim, e.key == VK_LEFT ? -1 : 1, dil_var);
                else if (e.key == VK_RETURN || e.key == VK_SPACE) {
                    if (secim < AYAR_SAY) degistir(a, secim, 1, dil_var);
                    else dugme = dg.tur[secim - AYAR_SAY];
                }
            } else if (e.type == PEV_MOUSEDOWN && e.button == 1) {
                int x, y; plat_get_cursor(&x, &y);
                int i = oge_bul(x, y, &dg);
                if (i >= 0 && i < AYAR_SAY) { secim = i; degistir(a, i, x < DEGER_X ? -1 : 1, dil_var); }
                else if (i >= AYAR_SAY) dugme = dg.tur[i - AYAR_SAY];
            }
            if (dugme == DG_DEVAM) { sonuc = 2; snprintf(a->boards, sizeof a->boards, "%s", dv.boards); }   /* kaydın paketi */
            else if (dugme == DG_BASLA) sonuc = 1;
            else if (dugme == DG_CIKIS) sonuc = 0;
        }
        int x, y; plat_get_cursor(&x, &y);
        if (x != fx || y != fy) { int i = oge_bul(x, y, &dg); if (i >= 0) secim = i; fx = x; fy = y; }
        a->tam_ekran = plat_is_fullscreen();          /* Alt+Enter / F11 ile değişmiş olabilir */

        int dl = a->dil;
        const YaziTakimi *k = dl == DIL_EN ? &ozgun : &takim[dl];
        const Metinler *m = &M[dl];
        memset(buf, 0, sizeof(uint32_t) * PLAT_W * PLAT_H);
        bantlar(buf, (float)plat_ticks_ms() / 1000.f);
        yaz_orta(&k->baslik, buf, 320, 92, "DX-BALL", RENK_NORMAL);
        yaz_orta(&k->satir, buf, 320, 126, M_(dl, m->ayarlar), RENK_NORMAL);
        for (int i = 0; i < AYAR_SAY; i++) {
            int kip = i == secim ? RENK_PARLAK : RENK_NORMAL;
            if ((i == A_DIL && !katman_var) || (i == A_BOLUM && !boards_count())) kip = RENK_SOLUK;
            yaz(&k->satir, buf, 60, SATIR_Y(i), etiket(i, dl), kip);
            if (i == A_DIL) {   /* dilin hemen yanında piksel bayrak, oklar dışta: "< TÜRKÇE [bayrak] >" */
                char sol[96]; snprintf(sol, sizeof sol, "< %s", deger(i, a, dl));
                int ws = genislik(&k->satir, sol), wsag = genislik(&k->satir, ">");
                int bosluk = 8, w = ws + bosluk + 22 + bosluk + wsag;
                int x0 = DEGER_X - w / 2;
                yaz(&k->satir, buf, x0, SATIR_Y(i), sol, kip);
                dil_bayragi(buf, dl, x0 + ws + bosluk, SATIR_Y(i) - 15);
                yaz(&k->satir, buf, x0 + ws + bosluk + 22 + bosluk, SATIR_Y(i), ">", kip);
            } else {
                char v[96]; snprintf(v, sizeof v, "< %s >", deger(i, a, dl));
                yaz_orta(&k->satir, buf, DEGER_X, SATIR_Y(i), v, kip);
            }
        }
        for (int j = 0; j < dg.say; j++) {
            char md[64];
            const char *ad;
            if (dg.tur[j] == DG_DEVAM) {
                snprintf(md, sizeof md, M_(dl, m->devam), dv.bolum + 1);
                ad = md;
            } else if (dg.tur[j] == DG_BASLA) ad = M_(dl, m->basla);
            else ad = M_(dl, m->cikis);
            yaz_orta_olcekli(&k->dugme, buf, 320, dg.y[j], ad, secim == AYAR_SAY + j ? RENK_ALTIN : RENK_NORMAL, DUGME_OLCEK);
        }
        /* imza (kullanıcı isteği): çevirili dillerde recomp + çeviri, orijinalde yalnız recomp */
        yaz(&k->kucuk, buf, 6, 474, M_(dl, m->imza), RENK_NORMAL);
        const char *ip = M_(dl, secim == A_BOLUM ? m->bolum_ipucu : m->ipucu);
        yaz(&k->kucuk, buf, 634 - genislik(&k->kucuk, ip), 474, ip, RENK_NORMAL);
        plat_present_rgb(buf);
    }

    plat_imlec_goster(0);
    free(buf);
    takim_bosalt(&ozgun);
    for (int k = 1; k < DIL_SAY; k++) takim_bosalt(&takim[k]);
    return sonuc;
}
