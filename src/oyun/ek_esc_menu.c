/*
 * Ek özellik (özgünde yok): oyun sırasında Esc ya da sağ tık ile duraklatma menüsü.
 *
 * Özgünde oyun sırasında Esc doğrudan ana menüye dönerdi (oyun kaybolurdu); sağ tıkın oyunda
 * işlevi yoktu (yalnız okunup siliniyordu). Burada ikisi de oyunun duraklatma bayrağını
 * (0x431c74) açar ve 32 bitlik bir kaplamada menü çizer:
 *     başlık  OYUN DURDU   (tam boy, seçeneklerden ayrı, altında ayırıcı çizgi)
 *     DEVAM ET / KAYDET VE ÇIK / ANA MENÜ / OYUNDAN ÇIK   (krom, %80 yumuşak küçültme)
 * Kaplama platformda bindirildiği için oyunun kendi çizim düzenine dokunulmaz.
 * Komut satırında --ozgun-esc (ya da ayar ekranında ESC MENÜSÜ: ORİJİNAL) özgün davranışı korur.
 */
#include "oyun.h"
#include "ek_esc_menu.h"
#include "ek_devam.h"
#include "ek_yazi.h"
#include <math.h>

#define SECENEK_SAY 4
#define BASLIK_Y    150       /* başlığın taban çizgisi */
#define CIZGI_Y     172       /* ayırıcı çizgi */
#define SATIR0      240       /* ilk seçeneğin taban çizgisi */
#define ADIM        42        /* %80 krom Ü noktalarıyla ~36 px */

static int      g_etkin = 1;
static int      g_acik;
static int      g_secim;
static int      g_kirli;
static int      g_fare_x, g_fare_y;     /* son bilinen imleç konumu */
static uint32_t *g_kap;                 /* 640x480 ARGB kaplama */
static Yazi     g_krom;                 /* THEFONT, 32 bit */
static int      g_krom_turkce = -1;     /* yüklü takımın dili (-1: yüklenmedi) */

/* imleç hangi seçeneğin üstünde (yoksa -1) */
static int imlec_secenek(int x, int y)
{
    for (int i = 0; i < SECENEK_SAY; i++) {
        int ty = SATIR0 + i * ADIM;
        if (y >= ty - 30 && y <= ty + 8 && x >= 120 && x < 520) return i;
    }
    return -1;
}

void esc_menu_etkin(int e) { g_etkin = e; }
int  esc_menu_acik(void) { return g_acik; }

static const char *secenek(int i)
{
    static const char *ad[SECENEK_SAY] = { "esc_devam", "esc_kaydet", "esc_ana_menu", "esc_cik" };
    static const char *ing[SECENEK_SAY] = { "RESUME", "SAVE AND QUIT", "MAIN MENU", "QUIT GAME" };
    const char *m = ek_metin(ad[i]);
    return m ? m : ing[i];
}

/* Krom yazı tipini (Türkçe katmandan ya da oyun klasöründen) menü paletiyle 32 bit yükle */
static int krom_hazirla(void)
{
    int tr = ceviri_acik();
    if (g_krom_turkce == tr && g_krom.n) return 1;
    yazi_bosalt(&g_krom);
    uint32_t pal[256];
    if (!palet_oku("MAINMENU.PCX", pal)) return 0;
    const char *dizin = tr && plat_overlay_dir()[0] ? plat_overlay_dir() : plat_data_dir();
    if (!yazi_yukle(&g_krom, dizin, "THEFONT.SBK", pal) && !yazi_yukle(&g_krom, plat_data_dir(), "THEFONT.SBK", pal)) return 0;
    g_krom_turkce = tr;
    return 1;
}

static void ciz(void)
{
    if (!g_kap) g_kap = (uint32_t *)malloc(sizeof(uint32_t) * PLAT_W * PLAT_H);
    for (int i = 0; i < PLAT_W * PLAT_H; i++) g_kap[i] = 0xc0000000u;        /* oyunu %75 karart */

    /* Başlık: tam boy, seçeneklerden ayrı */
    yaz_orta(&g_krom, g_kap, 320, BASLIK_Y, metin(0x416604), RENK_NORMAL);    /* OYUN DURDU / PAUSED */
    /* Ayırıcı: ortada parlak, uçlara doğru sönen ince mavi-gri çizgi */
    for (int x = 140; x < 500; x++) {
        float k = 1.f - fabsf((x - 320) / 180.f);
        uint32_t v = (uint32_t)(150 * k), m = (uint32_t)(200 * k);
        g_kap[CIZGI_Y * PLAT_W + x] = 0xff000000u | v << 16 | v << 8 | m;
    }
    for (int i = 0; i < SECENEK_SAY; i++)
        yaz_orta_olcekli(&g_krom, g_kap, 320, SATIR0 + i * ADIM, secenek(i),
                         i == g_secim ? RENK_ALTIN : RENK_NORMAL, DUGME_OLCEK);
    plat_set_overlay32(g_kap);
    g_kirli = 0;
}

int esc_menu_ac(void)
{
    if (!g_etkin || g_acik) return 0;
    /* yalnız oyun durumunda, can kaybı geçişi dışında ve oyun duraklatılmamışken */
    if (D32(0x431fd0) != 1 || D32(0x42ca5c) != 0 || D32(0x431c74) != 0) return 0;
    if (!krom_hazirla()) return 0;
    /* Oyunun duraklatma bayrağı. P tuşunun yolu (sub_404ad0) ekranı karartıp yeniden
     * açtığı için doğrudan bayrak kullanılır; ekrana "PAUSED" çizilmez, başlığı kaplama çizer. */
    D32(0x431c74) = 1;
    g_acik = 1; g_secim = 0; g_kirli = 1;
    g_fare_x = 320; g_fare_y = SATIR0 - 12;            /* imleç "DEVAM ET"in üstünde başlar */
    plat_set_cursor(g_fare_x, g_fare_y);
    plat_imlec_goster(1);
    ciz();
    return 1;
}

static void kapat(void)
{
    g_acik = 0;
    plat_set_overlay32(NULL);
    plat_imlec_goster(0);
}

static void sec(void)
{
    int s = g_secim;
    kapat();
    switch (s) {
    case 0:                                                /* devam: duraklatmadan çık */
        D32(0x431c74) = 0;
        break;
    case 1:                                                /* kaydet ve çık (ek_devam.c) */
        devam_kaydet();
        g_cikis_istegi = 1;
        break;
    case 2:                                                /* ana menü: özgün Esc davranışı */
        D32(0x431c74) = 0;
        D32(0x431fc8) = 1;
        D32(0x431fc4) = 0;
        break;
    case 3:                                                /* oyundan çık */
        g_cikis_istegi = 1;
        break;
    }
}

int esc_menu_olay(const PlatEvent *ev)
{
    if (!g_acik) return 0;
    switch (ev->type) {
    case PEV_KEYDOWN:
        if (ev->key == VK_ESCAPE) { g_secim = 0; sec(); }
        else if (ev->key == VK_UP || ev->key == 'W') { g_secim = (g_secim + SECENEK_SAY - 1) % SECENEK_SAY; g_kirli = 1; }
        else if (ev->key == VK_DOWN || ev->key == 'S') { g_secim = (g_secim + 1) % SECENEK_SAY; g_kirli = 1; }
        else if (ev->key == VK_RETURN || ev->key == VK_SPACE) sec();
        return 1;
    case PEV_KEYUP:
        return 1;
    case PEV_MOUSEDOWN:
        if (ev->button == 1) {
            int x, y, i; plat_get_cursor(&x, &y);
            i = imlec_secenek(x, y);
            if (i >= 0) { g_secim = i; sec(); }       /* yalnız bir seçeneğin üstünde tıklanınca */
        }
        else if (ev->button == 2) { g_secim = 0; sec(); }
        return 1;
    case PEV_MOUSEUP:
        return 1;
    default:
        return 0;   /* çıkış ve odak olayları oyuna gider */
    }
}

void esc_menu_kare(void)
{
    if (!g_acik) return;
    /* imleç bir seçeneğin üstündeyse onu seç */
    int x, y; plat_get_cursor(&x, &y);
    if (x != g_fare_x || y != g_fare_y) {
        int i = imlec_secenek(x, y);
        if (i >= 0 && i != g_secim) { g_secim = i; g_kirli = 1; }
        g_fare_x = x; g_fare_y = y;
    }
    /* başka bir yolla duraklatma kalktıysa ya da durum değiştiyse menüyü kapat */
    if (D32(0x431fd0) != 1 || D32(0x431c74) != 1) { kapat(); return; }
    if (g_kirli) ciz();
}
