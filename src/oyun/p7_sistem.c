#include "oyun.h"
#include "ek_esc_menu.h"
#include "ek_baslangic.h"
#include "ek_devam.h"
#include "ek_katman.h"
#include "ek_hazirla.h"
#include "ek_light.h"
#include "ek_giris_bayrak.h"

/* p7: sistem parçası (0x40b2d0-0x40dbf0) + main.
 * Ayrıntılar: cozumleme/notlar_p7.md */

#include <math.h>
#ifndef _WIN32
#include <dirent.h>
#include <strings.h>
#endif

/* WM_CLOSE / PostQuitMessage karşılığı (oyun.h'de bildirildi) */
int g_cikis_istegi;

/* PostQuitMessage karşılığı: ana döngü bunu görünce biter */
int p7_quit_posted;
int p7_quit_code;

/* Pencere tutamacı (0x434974) ve DirectSound için boş olmayan işaretler */
static int p7_hwnd_tag, p7_dsound_tag;

/* ------------------------------------------------------------ yardımcılar */

/* 0x40d710 vb.: açıyı 0..360 tablo indisine indirger (negatifte 360 - (-a % 360)) */
int32_t p7_aci_indis(int32_t aci)
{
    if (aci >= 0)
        return aci % 0x168;
    int32_t n = (int32_t)(0u - (uint32_t)aci);   /* neg eax */
    return 0x168 - n % 0x168;
}

/* DefWindowProcA karşılığı: yalnız WM_CLOSE -> DestroyWindow -> WM_DESTROY önemli */
int32_t p7_def_window_proc(void *hwnd, uint32_t msg, uint32_t wparam, int32_t lparam)
{
    (void)wparam; (void)lparam;
    if (msg == 0x10)                       /* WM_CLOSE */
        sub_40d130(hwnd, 2, 0, 0);         /* DestroyWindow -> WM_DESTROY */
    return 0;
}

/* ------------------------------------------------------------ 0x40b2d0 */

/* "DX-BALL" yazısının nokta deseni (yığına tek tek yazılan 287 bayt, 7 x 41) */
static const char p7_logo_desen[287 + 1] =
    "00000000000000000000000000000000000000000"
    "01110001000100000111100001000100000100000"
    "01001000101000000100010010100100000100000"
    "01000100010001110100100100010100000100000"
    "01001000101000000100010111110100000100000"
    "01110001000100000111100100010111110111110"
    "00000000000000000000000000000000000000000";

/* 0x40b2d0: logo noktalarının (x, y, açı, bayrak) tablosunu ve küçük daire tablosunu kurar */
void sub_40b2d0(void)
{
    int32_t x = 0x74, y = 0x29, aci = 0, i = 0;
    uint32_t a;
    for (a = 0x431fe4; a < 0x4331d4; a += 0x10, i++) {
        int8_t b = (int8_t)(p7_logo_desen[i] - '0');
        D32(a - 4) = x;
        D32(a) = y;
        D32(a + 4) = aci;
        D32(a + 8) = b;
        if (b == 1) {
            D32(a) = D32(a) - 5;
            D32(a + 4) = D32(a + 4) + 0x1e;
        }
        x += 0xa;
        aci += 0x14;
        if (x - 0x74 > 0x190) {
            y += 0xa;
            x = 0x74;
            aci = y - 0x29;
        }
    }
    /* 360 girdilik küçük elips: (cos*4/1024, sin*3/1024) */
    i = 0;
    for (a = 0x4331dc; a < 0x433d1c; a += 8, i++) {
        D32(a - 4) = sub_40d7f0(0, i, 4);
        D32(a) = sub_40d820(0, i, 3);
    }
}

/* ------------------------------------------------------------ 0x40ba40 */

/* 0x40ba40: açılış logosu karesi: 50 ms'de bir noktaları döndürüp çizer */
void sub_40ba40(void)
{
    DDRect r;
    DDSurf *s;
    uint32_t a;

    if (!sub_40db80(DU32(0x4331d0), 0x32))
        return;
    sub_40bd60((DDSurf *)PSLOT(0x4349b4));

    r.left = 0x70; r.top = 0x25; r.right = 0x212; r.bottom = 0x73;
    dds_bltfast((DDSurf *)PSLOT(0x434960), 0x70, 0x25, (DDSurf *)PSLOT(0x431fcc), &r, 0x10);

    /* GetSurfaceDesc + Lock */
    s = (DDSurf *)PSLOT(0x434960);
    {
        int32_t pitch = s->pitch;
        uint8_t *px = s->px;
        for (a = 0x431fe8; a < 0x4331d8; a += 0x10) {
            if (D32(a + 4) != 0)
                continue;
            int32_t ang = D32(a) + 0x1e;
            D32(a) = ang;
            if (ang > 0x167)
                D32(a) = ang % 0x168;
            ang = D32(a);
            int32_t ofs = (int32_t)((uint32_t)(D32(0x4331dc + ang * 8) + D32(a - 4)) * (uint32_t)pitch
                                    + (uint32_t)D32(0x4331d8 + ang * 8) + (uint32_t)D32(a - 8));
            px[ofs] = 0xc8;
        }
    }
    /* Unlock: hiçbir şey */

    for (a = 0x431fe8; a < 0x4331d8; a += 0x10) {
        if (D32(a + 4) != 1)
            continue;
        int32_t ang = D32(a) + 0x1e;
        D32(a) = ang;
        if (ang > 0x167)
            D32(a) = ang % 0x168;
        ang = D32(a);
        sub_40bd90(1, D32(0x4331d8 + ang * 8) + D32(a - 8), D32(0x4331dc + ang * 8) + D32(a - 4));
    }
    sub_401350(r.left, r.top, r.right, r.bottom);
    sub_402af0(0xc8, 0xcf, 1);
    DU32(0x4331d0) = sub_40db20();
}

/* ------------------------------------------------------------ 0x40bbf0 */

/* 0x40bbf0: (a != 0 ise) paleti karartıp yüzeyleri temizler, bankaları, sesleri ve müziği bırakır */
void sub_40bbf0(int32_t a)
{
    DDRect r;
    r.left = 0; r.top = 0; r.right = 0x280; r.bottom = 0x1e0;
    if (a == 0)
        return;
    sub_402770(1, 6, 0, 0xff, 0);
    sub_402710((DDSurf *)PSLOT(0x4349b4), 0);
    sub_402710((DDSurf *)PSLOT(0x4349ac), 0);
    if (D32(0x417a04) == 0)
        dds_blt((DDSurf *)PSLOT(0x4349b0), &r, (DDSurf *)PSLOT(0x4349b4), &r, 0x1000000, 0);
    sub_40bcc0();
    sub_402f90();
    sub_402200();
}

/* ------------------------------------------------------------ 0x40bc90 */

/* 0x40bc90: üç sprite bankasını boşaltır (sayı 0, girdiler NULL; bellek bırakılmaz) */
void sub_40bc90(void)
{
    uint32_t b;
    int k;
    for (b = 0x433d18; b < 0x434960; b += 0x418) {
        D32(b + 0x3fc) = 0;
        for (k = 0; k < 0xff; k++)
            PSLOT(b + k * 4) = NULL;
    }
}

/* ------------------------------------------------------------ 0x40bcc0 */

/* 0x40bcc0: üç bankadaki tüm sprite'ları bırakır (geçerli banka 2 kalır) */
void sub_40bcc0(void)
{
    int32_t banka = 0;
    uint32_t a;
    for (a = 0x434114; a < 0x434d5c; a += 0x418, banka++) {
        D32(a) = 0;
        sub_40bd70(banka);
        for (int32_t i = 0; i <= 0xfe; i++)
            sub_40c510(i);
    }
}

/* ------------------------------------------------------------ 0x40bd00 */

/* 0x40bd00: video belleğindeki (bayrak 1) bankaları Restore edip dosyadan yeniden yükler */
void sub_40bd00(void)
{
    int32_t banka = 0;
    uint32_t b;
    for (b = 0x433d18; b < 0x434960; b += 0x418, banka++) {
        if (D32(b + 0x400) != 1)
            continue;
        for (int k = 0; k < 0xff; k++) {
            P7Sprite *e = (P7Sprite *)PSLOT(b + k * 4);
            if (e && e->surf) {
                /* IDirectDrawSurface::Restore: hiçbir şey */
            }
        }
        sub_40c080(banka, 1, (const char *)DPTR(b + 0x404));
    }
}

/* 0x40bd60: çizim hedefi yüzeyini seçer (0x434960) */
void sub_40bd60(DDSurf *s) { PSLOT(0x434960) = s; }
/* 0x40bd70: geçerli sprite bankasını seçer (0x434968) */
void sub_40bd70(int32_t banka) { D32(0x434968) = banka; }
/* 0x40bd80: yazı tipi bankasını seçer (0x43496c) */
void sub_40bd80(int32_t banka) { D32(0x43496c) = banka; }

/* 0x40bd90: geçerli bankadan i. sprite'ı renk anahtarlı BltFast ile hedefe çizer */
void sub_40bd90(int32_t i, int32_t x, int32_t y)
{
    P7Sprite *e = P7_SPRITE(D32(0x434968), i);
    dds_bltfast((DDSurf *)PSLOT(0x434960), x, y, e->surf, &e->rect, 0x11);
}

/* 0x40bdd0: aynısı, renk anahtarsız */
void sub_40bdd0(int32_t i, int32_t x, int32_t y)
{
    P7Sprite *e = P7_SPRITE(D32(0x434968), i);
    dds_bltfast((DDSurf *)PSLOT(0x434960), x, y, e->surf, &e->rect, 0x10);
}

/* ------------------------------------------------------------ 0x40be10 */

/* 0x40be10: çizim hedefinin (x,y,w,h) bölgesini kopyalayıp geçerli bankada i. sprite yapar */
void sub_40be10(int32_t i, int32_t x, int32_t y, int32_t w, int32_t h)
{
    DDRect r;
    P7Sprite *e;
    uint32_t yuva;

    sub_40c510(i);
    e = (P7Sprite *)malloc(sizeof(P7Sprite));   /* özgünde malloc(0x2d) */
    if (e == NULL)
        exit(1);
    yuva = P7_BANKA(D32(0x434968)) + (uint32_t)i * 4;
    PSLOT(yuva) = e;
    e->w = w;
    e->h = h;
    e->ck = 0;
    e->alt = 0;
    e->rect.top = 0;
    e->rect.left = 0;
    e->rect.bottom = h;
    e->rect.right = w;

    /* CreateSurface(DDSD_CAPS|HEIGHT|WIDTH|PITCH, OFFSCREENPLAIN|SYSTEMMEMORY) */
    e->surf = dds_create(w, h);
    if (e->surf == NULL)
        return;                                   /* DD hata dönüşü */
    dds_set_colorkey(e->surf, 0);                 /* SetColorKey(SRCBLT, {0,0}) */
    e->pitch = e->surf->pitch;                    /* GetSurfaceDesc döngüsü */

    r.left = x; r.top = y; r.right = x + w; r.bottom = y + h;
    dds_blt(e->surf, &e->rect, (DDSurf *)PSLOT(0x434960), &r, 0x1000000, 0);
}

/* ------------------------------------------------------------ 0x40c080 */

/* 0x40c080: .sbk sprite bankası dosyasını okuyup bankaya yükler */
void sub_40c080(int32_t banka, int32_t bayrak, const char *ad)
{
    int32_t eski = D32(0x434968);
    int32_t sayi = 0, w = 0, h = 0, alt = 0;
    uint8_t ck = 0;
    int32_t i;
    FILE *f;

    sub_40bd70(banka);
    for (i = 1; i < 0xfe; i++)
        sub_40c510(i);

    PSLOT(0x434964) = crt_fopen(ad, (const char *)DPTR(0x416060));   /* "rb" */
    if (PSLOT(0x434964) == NULL)
        exit(1);
    fread(&sayi, 4, 1, (FILE *)PSLOT(0x434964));

    for (i = 1; i < sayi + 1; i++) {
        uint8_t *tampon;
        P7Sprite *e;
        int32_t boy, b;

        f = (FILE *)PSLOT(0x434964);
        fread(&w, 4, 1, f);
        fread(&h, 4, 1, f);
        fread(&ck, 1, 1, f);
        fread(&alt, 4, 1, f);
        boy = (int32_t)((uint32_t)h * (uint32_t)w);
        tampon = (uint8_t *)malloc((size_t)(uint32_t)(boy + 3));
        if (tampon == NULL)
            exit(1);
        e = (P7Sprite *)malloc(sizeof(P7Sprite));   /* özgünde malloc(0x2d) */
        if (e == NULL)
            exit(1);
        b = D32(0x434968);
        PSLOT(P7_BANKA(b) + (uint32_t)i * 4) = e;
        fread(tampon, 1, (size_t)(uint32_t)boy, (FILE *)PSLOT(0x434964));

        D32(P7_BANKA(b) + 0x3fc) = sayi;
        D32(P7_BANKA(b) + 0x400) = bayrak;
        strcpy((char *)DPTR(P7_BANKA(b) + 0x404), ad);

        e->w = w;
        e->h = h;
        e->ck = ck;
        e->alt = alt;
        e->rect.top = 0;
        e->rect.left = 0;
        e->rect.bottom = h;
        e->rect.right = w;

        /* CreateSurface: bayrak 1 ise OFFSCREENPLAIN (0x40), değilse + SYSTEMMEMORY (0x840) */
        e->surf = dds_create(w, h);
        if (e->surf == NULL)
            return;            /* özgünde de dosya kapatılmadan, banka geri alınmadan çıkar */
        dds_set_colorkey(e->surf, 0);     /* SetColorKey(SRCBLT, {0,0}): dosyadaki ck değil 0 */
        {
            int32_t pitch = e->surf->pitch;   /* GetSurfaceDesc */
            uint8_t *px;
            int32_t src = 0;
            e->pitch = pitch;
            px = e->surf->px;                 /* Lock */
            /* Satırlar dosyada alttan üste */
            if (h - 1 >= 0) {
                int32_t ofs = (int32_t)((uint32_t)(h - 1) * (uint32_t)pitch);
                int32_t satir = h;
                do {
                    if (w - 1 >= 0) {
                        int32_t o = ofs, k = 0;
                        do {
                            px[o] = tampon[src];
                            src++;
                            k++;
                            o++;
                        } while (k <= w - 1);
                    }
                    ofs -= pitch;
                    satir--;
                } while (satir != 0);
            }
            /* Unlock */
        }
        free(tampon);
    }
    fclose((FILE *)PSLOT(0x434964));
    sub_40bd70(eski);
}

/* ------------------------------------------------------------ 0x40c510 */

/* 0x40c510: geçerli bankadaki i. sprite'ı (yüzey + yapı) bırakır */
void sub_40c510(int32_t i)
{
    uint32_t yuva = P7_BANKA(D32(0x434968)) + (uint32_t)i * 4;
    P7Sprite *e = (P7Sprite *)PSLOT(yuva);
    if (e == NULL)
        return;
    if (e->surf) {
        dds_free(e->surf);        /* Release */
        e->surf = NULL;
    }
    free(e);
    PSLOT(P7_BANKA(D32(0x434968)) + (uint32_t)i * 4) = NULL;
}

/* ------------------------------------------------------------ yazı */

/* 0x40c5a0: yazı tipi bankasından ch karakterini (x, taban y) konumuna çizer; genişliği döndürür */
int32_t sub_40c5a0(int32_t ch, int32_t x, int32_t y)
{
    DDRect r;
    P7Sprite *e;
    int32_t idx = sub_40c660(ch);
    if (idx == 0)
        return 0;
    e = P7_SPRITE(D32(0x43496c), idx);
    r.left = x;
    r.top = y - e->h - e->alt;
    r.right = e->w + x;
    r.bottom = y - e->alt;
    dds_blt((DDSurf *)PSLOT(0x434960), &r, e->surf, &e->rect, 0x1008000, 0);
    return P7_SPRITE(D32(0x43496c), idx)->w;
}

/* 0x40c660: karakter kodunu yazı tipi bankasındaki indise çevirir (yoksa 0) */
int32_t sub_40c660(int32_t ch)
{
    int32_t fb = D32(0x43496c);
    int32_t sayi = D32(P7_BANKA(fb) + 0x3fc);
    uint8_t c = (uint8_t)ch;
    int32_t i = 0;
    for (;;) {
        i++;
        if (i >= sayi)
            break;
        if (c == P7_SPRITE(fb, i)->ck)
            break;
    }
    if (i == sayi)
        i = 0;
    return i;
}

/* 0x40c6b0: n karakterlik metni (x, y)'den başlayarak yazar */
void sub_40c6b0(int32_t x, int32_t y, int32_t n, const char *s)
{
    int32_t eax = 0, i;
    if (n <= 0)
        return;
    for (i = 0; i < n; i++) {
        x += eax;
        /* özgünde yalnız al değişir; 40c660 yalnız alt baytı kullanır */
        eax = (int32_t)(((uint32_t)eax & 0xffffff00u) | (uint8_t)s[i]);
        eax = sub_40c5a0(eax, x, y);
        if (eax == 0) {
            int32_t g = P7_SPRITE(D32(0x43496c), 1)->w;
            eax = g / 2;                         /* boşluk: 1. glifin yarısı */
        } else {
            eax += D32(0x4179f8);                /* harf aralığı */
        }
    }
}

/* 0x40c720: metni x'e ortalayarak yazar */
void sub_40c720(int32_t x, int32_t y, int32_t n, const char *s)
{
    int32_t w = sub_40c760(n, s);
    sub_40c6b0(x - w / 2, y, n, s);
}

/* 0x40c760: n karakterlik metnin piksel genişliği */
int32_t sub_40c760(int32_t n, const char *s)
{
    int32_t top = 0, i;
    if (n <= 0)
        return 0;
    for (i = 0; i < n; i++) {
        int32_t fb = D32(0x43496c);
        int32_t k = 0, w;
        for (;;) {
            k++;
            if (k >= D32(P7_BANKA(fb) + 0x3fc))
                break;
            if ((uint8_t)s[i] == P7_SPRITE(fb, k)->ck)
                break;
        }
        if (k == D32(P7_BANKA(fb) + 0x3fc))
            k = 0;
        if (k == 0)
            w = P7_SPRITE(fb, 1)->w / 2;
        else
            w = P7_SPRITE(fb, k)->w + D32(0x4179f8);
        top += w;
    }
    return top;
}

/* ------------------------------------------------------------ DirectDraw kurulumu */

/* Pencere oluşturma sırasında Windows'un gönderdiği iletiler:
 * WM_CREATE, ilk ShowWindow/SetFocus ile WM_ACTIVATEAPP(TRUE) + WM_SETFOCUS. */
static void p7_pencere_iletileri(void)
{
    sub_40d130(PSLOT(0x434974), 1, 0, 0);       /* WM_CREATE */
}
static void p7_etkinlesme_iletileri(void)
{
    sub_40d130(PSLOT(0x434974), 0x1c, 1, 0);    /* WM_ACTIVATEAPP(TRUE) -> 0x43498c = 1 */
    sub_40d130(PSLOT(0x434974), 7, 0, 0);       /* WM_SETFOCUS */
}

/* 0x40c810: tam ekran DirectDraw kurulumu (640x480x8, exclusive, arka tamponlu birincil) */
int32_t sub_40c810(void *hinst, int32_t ncmdshow)
{
    uint32_t caps_dwCaps, caps_vidmemfree;
    (void)hinst; (void)ncmdshow;

    /* RegisterClassA (WindowProc 40d130) + CreateWindowExA(WS_POPUP, 640x480) */
    PSLOT(0x434974) = &p7_hwnd_tag;
    p7_pencere_iletileri();
    if (PSLOT(0x434974) == NULL)
        return 0;
    /* ShowWindow(ncmdshow), UpdateWindow, SetFocus, ShowWindow(SW_HIDE) */
    p7_etkinlesme_iletileri();
    sub_402c60(0);                       /* DirectSound kurulumu (hwnd yok: 0) */
    /* ShowWindow(SW_SHOW) */

    if (sub_40dbe0(NULL, &PSLOT(0x4349a8), NULL) != 0) {
        fprintf(stderr, "%s: %s\n", (const char *)DPTR(0x41639c), (const char *)DPTR(0x417aac));
        g_cikis_istegi = 1;              /* DestroyWindow */
        return 0;
    }
    /* SetCooperativeLevel(DDSCL_EXCLUSIVE|FULLSCREEN) -> DD_OK */
    /* SetDisplayMode(640, 480, 8) -> DD_OK */

    D32(0x417a04) = 0;
    /* GetCaps karşılığı: donanım hızlandırma VAR (DDCAPS_NOHARDWARE 0x2000000 yok),
     * boş video belleği bol (dwVidMemFree >= 0x4baf0). */
    caps_dwCaps = 0;
    caps_vidmemfree = 0x01000000;
    if (caps_dwCaps & 0x2000000) {
        D32(0x4349c8) = 1;
        D32(0x417a08) = 1;
    } else {
        D32(0x4349c8) = 0;
        D32(0x417a08) = 0;
    }
    if (D32(0x417a08) == 0 && caps_vidmemfree < 0x4baf0) {
        D32(0x4349c8) = 1;
        D32(0x4349cc) = 1;
    }

    /* Birincil yüzey: 4179fc != 0 ise FLIP|COMPLEX, arka tampon sayısı = 4179fc */
    PSLOT(0x4349ac) = plat_screen();
    if (PSLOT(0x4349ac) == NULL) {
        fprintf(stderr, "%s: %s\n", (const char *)DPTR(0x41639c), (const char *)DPTR(0x417a0c));
        g_cikis_istegi = 1;
        return 0;
    }
    if (D32(0x4179fc) != 0) {
        PSLOT(0x4349b0) = dx_back();     /* GetAttachedSurface(DDSCAPS_BACKBUFFER) */
        if (PSLOT(0x4349b0) == NULL) {
            g_cikis_istegi = 1;
            return 0;
        }
    }
    /* 640x480 offscreen (DDSCAPS_OFFSCREENPLAIN) */
    PSLOT(0x4349b4) = dds_create(0x280, 0x1e0);
    if (PSLOT(0x4349b4) == NULL) {
        g_cikis_istegi = 1;
        return 0;
    }
    if (D32(0x43499c) == 1) {
        PSLOT(0x4349bc) = dx_clipper();  /* CreateClipper; SetHWnd; SetClipper(birincil/arka) */
    }
    sub_40bc90();
    sub_40bd60((DDSurf *)PSLOT(0x4349ac));
    return 1;
}

/* 0x40cc60: pencere kipi DirectDraw kurulumu (DDSCL_NORMAL, tek birincil + offscreen, isteğe bağlı clipper) */
int32_t sub_40cc60(void *hinst, int32_t ncmdshow)
{
    uint32_t caps_dwCaps;
    (void)hinst; (void)ncmdshow;

    PSLOT(0x434974) = &p7_hwnd_tag;
    p7_pencere_iletileri();
    if (PSLOT(0x434974) == NULL)
        return 0;
    p7_etkinlesme_iletileri();
    sub_402c60(0);

    if (sub_40dbe0(NULL, &PSLOT(0x4349a8), NULL) != 0) {
        fprintf(stderr, "%s: %s\n", (const char *)DPTR(0x41639c), (const char *)DPTR(0x417aac));
        g_cikis_istegi = 1;
        return 0;
    }
    /* SetCooperativeLevel(DDSCL_NORMAL) -> DD_OK */

    D32(0x417a04) = 1;
    D32(0x4179fc) = 0;
    caps_dwCaps = 0;                                  /* GetCaps: NOHARDWARE yok */
    D32(0x417a08) = (int32_t)((caps_dwCaps >> 0x19) & 1);

    PSLOT(0x4349ac) = plat_screen();                  /* DDSCAPS_PRIMARYSURFACE */
    if (PSLOT(0x4349ac) == NULL) {
        fprintf(stderr, "%s: %s\n", (const char *)DPTR(0x41639c), (const char *)DPTR(0x417bc0));
        g_cikis_istegi = 1;
        return 0;
    }
    PSLOT(0x4349b4) = dds_create(0x280, 0x1e0);
    if (PSLOT(0x4349b4) == NULL) {
        fprintf(stderr, "%s: %s\n", (const char *)DPTR(0x41639c), (const char *)DPTR(0x417b8c));
        g_cikis_istegi = 1;
        return 0;
    }
    if (D32(0x43499c) == 1) {
        /* CreateClipper, SetHWnd, birincile SetClipper: birincile çizim artık
         * dds_blt_clipped ile kırpmalı yapılmalı (bkz. notlar). */
        PSLOT(0x4349bc) = dx_clipper();
    }
    sub_40bc90();
    sub_40bd60((DDSurf *)PSLOT(0x4349ac));
    return 1;
}

/* ------------------------------------------------------------ 0x40d010 WinMain */

/* Kare sonunda ekrana basma: oyun Flip yaptıysa dx_flip zaten bastı. Flip
 * yapılmayan yollarda (pencere kipi, 4349c8 kirli dikdörtgen yolu, birincile
 * doğrudan çizen ekranlar) birincil yüzeyi en çok ~60 Hz ile basarız. */
static uint32_t p7_son_flip, p7_son_basma;

static void p7_kare(void)
{
    uint8_t *once = plat_screen()->px;
    uint32_t simdi;
    /* WM_MOUSEMOVE dalı: GetCursorPos -> 434980/434984 -> 434970/434978 */
    sub_40d130(PSLOT(0x434974), 0x200, 0, 0);
    sub_40ab10();
    esc_menu_kare();
    simdi = plat_ticks_ms();
    if (plat_screen() != NULL && plat_screen()->px != once) {
        p7_son_flip = simdi;           /* dx_flip birincil/arka tamponu değiştirdi ve bastı */
        p7_son_basma = simdi;
    } else if (simdi - p7_son_flip >= 50 && simdi - p7_son_basma >= 16) {
        dx_present();
        p7_son_basma = simdi;
    }
}

/* PlatEvent -> WindowProc iletisi */
static void p7_olay_isle(const PlatEvent *ev)
{
    void *hwnd = PSLOT(0x434974);
    if (esc_menu_olay(ev)) return;      /* ek: Esc menüsü açıkken girdi menüye gider */
    /* ek: oyunda sağ tıkın özgün işlevi yok (yalnız okunup siliniyor): duraklatma menüsünü açar */
    if (ev->type == PEV_MOUSEDOWN && ev->button == 2 && esc_menu_ac()) return;
    switch (ev->type) {
    case PEV_QUIT:
        sub_40d130(hwnd, 0x10, 0, 0);                  /* WM_CLOSE */
        break;
    case PEV_KEYDOWN:
        sub_40d130(hwnd, 0x100, (uint32_t)ev->key, 0);
        break;
    case PEV_KEYUP:
        sub_40d130(hwnd, 0x101, (uint32_t)ev->key, 0);
        break;
    case PEV_MOUSEDOWN:
        sub_40d130(hwnd, ev->button == 1 ? 0x201 : ev->button == 2 ? 0x204 : 0x207, 0, 0);
        break;
    case PEV_MOUSEUP:
        sub_40d130(hwnd, ev->button == 1 ? 0x202 : ev->button == 2 ? 0x205 : 0x208, 0, 0);
        break;
    case PEV_ACTIVATE:
        if (ev->active) {
            sub_40d130(hwnd, 0x1c, 1, 0);              /* WM_ACTIVATEAPP(TRUE) */
            sub_40d130(hwnd, 7, 0, 0);                 /* WM_SETFOCUS */
        } else {
            sub_40d130(hwnd, 0x1c, 0, 0);              /* WM_ACTIVATEAPP(FALSE) */
            sub_40d130(hwnd, 8, 0, 0);                 /* WM_KILLFOCUS */
        }
        break;
    default:
        break;
    }
}

/* 0x40d010: WinMain: tek kopya denetimi, DirectDraw kurulumu, tablolar, ileti döngüsü */
int32_t sub_40d010(void *hinst, void *hprev, const char *cmdline, int32_t ncmdshow)
{
    int32_t ok;
    int x, y;
    int kapandi = 0;
    (void)hprev; (void)cmdline;

    if (sub_40d4b0() == 0) {
        fprintf(stderr, "%s: %s\n", (const char *)DPTR(0x41639c), (const char *)DPTR(0x417c30));
        exit(0);
    }
    if (D32(0x434998) != 0)
        ok = sub_40cc60(hinst, ncmdshow);
    else
        ok = sub_40c810(hinst, ncmdshow);
    if (ok == 0)
        return 0;

    sub_40dba0();
    sub_40d6b0();
    D32(0x434994) = 0;
    D32(0x434988) = 0;
    plat_get_cursor(&x, &y);                            /* GetCursorPos(0x434980) */
    D32(0x434980) = x;
    D32(0x434984) = y;
    D32(0x434990) = 0;
    D32(0x434970) = D32(0x434980);
    D32(0x434978) = D32(0x434984);

    p7_son_flip = p7_son_basma = plat_ticks_ms();
    for (;;) {
        PlatEvent ev;
        /* PostMessage(WM_CLOSE) / DestroyWindow karşılığı */
        if (g_cikis_istegi && !kapandi) {
            kapandi = 1;
            sub_40d130(PSLOT(0x434974), 0x10, 0, 0);    /* WM_CLOSE -> WM_DESTROY */
        }
        if (p7_quit_posted)                             /* GetMessage WM_QUIT aldı */
            return p7_quit_code;
        memset(&ev, 0, sizeof ev);
        if (plat_poll_event(&ev)) {                     /* PeekMessage */
            p7_olay_isle(&ev);
            continue;
        }
        if (D32(0x43498c) != 0)
            p7_kare();
        else
            plat_sleep_ms(10);                          /* WaitMessage */
    }
}

/* ------------------------------------------------------------ 0x40d130 WindowProc */

/* 0x40d130: WindowProc */
int32_t sub_40d130(void *hwnd, uint32_t msg, uint32_t wparam, int32_t lparam)
{
    switch (msg) {
    case 1:                                    /* WM_CREATE */
    case 0x14:                                 /* WM_ERASEBKGND */
        return 0;

    case 2:                                    /* WM_DESTROY */
        sub_40ae50(0);
        sub_403460();
        sub_402200();
        if (PSLOT(0x4349a8) != NULL) {
            sub_40bcc0();
            if (PSLOT(0x4349b4) != NULL) {
                dds_free((DDSurf *)PSLOT(0x4349b4));
                PSLOT(0x4349b4) = NULL;
            }
            if (PSLOT(0x4349ac) != NULL) {
                /* birincil plat_screen(): bırakılmaz */
                PSLOT(0x4349ac) = NULL;
                PSLOT(0x4349b0) = NULL;
            }
            if (PSLOT(0x4349b8) != NULL)
                PSLOT(0x4349b8) = NULL;
            PSLOT(0x4349a8) = NULL;
        }
        sub_40d500();
        p7_quit_posted = 1;                    /* PostQuitMessage(wParam) */
        p7_quit_code = (int32_t)wparam;
        return 0;

    case 7:                                    /* WM_SETFOCUS */
        D32(0x4349d0) = 0;
        if (PSLOT(0x4349a8) != NULL)
            sub_402c80(0);                     /* hwnd yerine 0 */
        sub_4021a0();
        return 0;

    case 8:                                    /* WM_KILLFOCUS */
        if (D32(0x4349d0) == 0)
            sub_402f20();
        sub_4021d0();
        D32(0x4349a4) = 1;
        return 0;

    case 0x1c:                                 /* WM_ACTIVATEAPP */
        D32(0x43498c) = (int32_t)wparam;
        D32(0x434994) = 0;
        D32(0x434988) = 0;
        return 0;

    case 0x20:                                 /* WM_SETCURSOR: SetCursor(NULL) */
        return 1;

    case 0x48:                                 /* WM_POWER */
        if (wparam == 1)
            D32(0x4349d0) = (int32_t)wparam;
        if (wparam == 3 || wparam == 2)
            D32(0x4349d0) = 0;
        return 0;

    case 0x100: {                              /* WM_KEYDOWN */
        uint32_t vk = wparam;
        if (vk == 0x1b && esc_menu_ac()) {
            /* ek: oyun sırasında Esc duraklatma menüsünü açar (ek_esc_menu.c) */
        } else if (vk == 0x1b) {
            if (D32(0x431fd0) == 0) {
                sub_40aca0(1);
                g_cikis_istegi = 1;            /* PostMessageA(hwnd, WM_CLOSE) */
            } else {
                D32(0x431fc8) = 1;
                D32(0x431fc4) = 0;
            }
        } else {
            sub_40abf0((int32_t)vk);
        }
        if (vk == 0x11)
            D32(0x434994) = 1;
        if (vk == 0x10)
            D32(0x434988) = 1;
        return 0;
    }

    case 0x101:                                /* WM_KEYUP */
        if (wparam == 0x11)
            D32(0x434994) = 0;
        if (wparam == 0x10)
            D32(0x434988) = 0;
        return 0;

    case 0x200: {                              /* WM_MOUSEMOVE */
        int x, y;
        plat_get_cursor(&x, &y);               /* GetCursorPos(0x434980) */
        D32(0x434980) = x;
        D32(0x434984) = y;
        D32(0x434970) = D32(0x434980);
        D32(0x434978) = D32(0x434984);
        return p7_def_window_proc(hwnd, msg, wparam, lparam);
    }

    case 0x201:                                /* WM_LBUTTONDOWN: SetCapture */
        D32(0x434990) = 1;
        return 0;
    case 0x204:                                /* WM_RBUTTONDOWN: SetCapture */
        D32(0x434990) = 2;
        return 0;
    case 0x202:                                /* WM_LBUTTONUP: ReleaseCapture */
    case 0x205:                                /* WM_RBUTTONUP */
        D32(0x434990) = 0;
        return 0;

    case 0x218:                                /* WM_POWERBROADCAST */
        if (wparam == 0 || wparam == 4)
            D32(0x4349d0) = 1;
        if (wparam == 2 || wparam == 6 || wparam == 7)
            D32(0x4349d0) = 0;
        return 0;

    case 0x311:                                /* WM_PALETTECHANGED */
        if (PSLOT(0x4349a8) != NULL && PSLOT(0x4349ac) != NULL && D32(0x417a00) == 0)
            plat_set_palette(0, 0x100, DPTR(0x42c148));   /* SetEntries(0, 0, 256, 42c148) */
        return 0;

    default:
        return p7_def_window_proc(hwnd, msg, wparam, lparam);
    }
}

/* ------------------------------------------------------------ küçük işlevler */

/* 0x40d4b0: "DX-Ball" semaforu ile tek kopya denetimi (her zaman başarılı) */
int32_t sub_40d4b0(void)
{
    /* OpenSemaphoreA başarısız -> CreateSemaphoreA; tutamaç 0x4349a0 */
    D32(0x4349a0) = 1;
    return D32(0x4349a0);
}

/* 0x40d500: semafor tutamacını kapatır */
void sub_40d500(void)
{
    if (D32(0x4349a0) != 0)
        D32(0x4349a0) = 0;              /* CloseHandle */
}

/* 0x40d520: n+1 tıklama bölgesi kaydını (0x4349d8, 20 bayt) sıfırlar */
void sub_40d520(int32_t n)
{
    int32_t k = n + 1;
    D32(0x435cf4) = k;
    if (k >= 0) {
        uint32_t a = 0x4349dc;
        int32_t say = k + 1;
        do {
            D32(a - 4) = 0;
            D32(a) = 0;
            D32(a + 4) = 0;
            D32(a + 8) = 0;
            D32(a + 0xc) = 0;
            a += 0x14;
        } while (--say != 0);
    }
}

/* 0x40d550: i. tıklama bölgesini (l, t, r, b) olarak tanımlar ve etkinleştirir */
void sub_40d550(int32_t i, int32_t l, int32_t t, int32_t r, int32_t b)
{
    uint32_t a = 0x4349d8 + (uint32_t)i * 0x14;
    D32(a) = l;
    D32(a + 4) = t;
    D32(a + 8) = r;
    D32(a + 0xc) = b;
    D32(a + 0x10) = 1;
}

/* 0x40d590: (x, y) noktasını içeren son etkin bölgenin indisi (1'den başlar; yoksa 0) */
int32_t sub_40d590(int32_t x, int32_t y)
{
    int32_t n = D32(0x435cf4);
    int32_t k = 1, sonuc = 0;
    uint32_t a = 0x4349ec;
    if (n <= 1)
        return 0;
    do {
        if (D32(a + 0x10) != 0 && x >= D32(a) && x <= D32(a + 8) &&
            y >= D32(a + 4) && y <= D32(a + 0xc))
            sonuc = k;
        k++;
        a += 0x14;
    } while (k < n);
    return sonuc;
}

static int32_t p7_abs(int32_t v)
{
    uint32_t s = (uint32_t)(v >> 31);
    return (int32_t)(((uint32_t)v ^ s) - s);
}

/* 0x40d5e0: iki dikdörtgen merkez uzaklığına göre çakışıyor mu */
int32_t sub_40d5e0(int32_t l1, int32_t t1, int32_t r1, int32_t b1,
                   int32_t l2, int32_t t2, int32_t r2, int32_t b2)
{
    int32_t h1 = b1 - t1, w2 = r2 - l2, h2 = b2 - t2, w1 = r1 - l1;
    int32_t yh1 = h1 / 2, yw1 = w1 / 2;
    int32_t dy = p7_abs(t1 - h2 / 2 - t2 + yh1);
    int32_t dx = p7_abs(l1 - w2 / 2 - l2 + yw1);
    if (dx <= (w2 + w1) / 2 && dy <= (h2 + h1) / 2)
        return 1;
    if (dx < yw1 && dy < yh1)
        return 1;
    return 0;
}

/* 0x40d6b0: 0..360 derece için sin/cos x 1024 tablolarını kurar (0x4351a8 sin, 0x435750 cos) */
void sub_40d6b0(void)
{
    int32_t i;
    for (i = 0; i <= 0x168; i++) {
        double a = (double)i * DF64(0x415250);           /* 0.0174532777... */
        D32(0x435750 + i * 4) = crt_ftol(cos(a) * DF64(0x415258));   /* * 1024 */
        D32(0x4351a8 + i * 4) = crt_ftol(sin(a) * DF64(0x415258));
    }
}

/* 0x40d710: sin(aci) * 1024 */
int32_t sub_40d710(int32_t aci) { return D32(0x4351a8 + p7_aci_indis(aci) * 4); }
/* 0x40d740: cos(aci) * 1024 */
int32_t sub_40d740(int32_t aci) { return D32(0x435750 + p7_aci_indis(aci) * 4); }
/* 0x40d770: sin(aci) (tablo / 1024) */
double sub_40d770(int32_t aci) { return (double)D32(0x4351a8 + p7_aci_indis(aci) * 4) * DF64(0x415260); }
/* 0x40d7b0: cos(aci) (tablo / 1024) */
double sub_40d7b0(int32_t aci) { return (double)D32(0x435750 + p7_aci_indis(aci) * 4) * DF64(0x415268); }

/* 0x40d7f0: taban + cos(aci) * r / 1024 (sıfıra doğru) */
int32_t sub_40d7f0(int32_t taban, int32_t aci, int32_t r)
{
    int32_t v = (int32_t)((uint32_t)sub_40d740(aci) * (uint32_t)r);
    return taban + v / 1024;
}

/* 0x40d820: taban + sin(aci) * r / 1024 */
int32_t sub_40d820(int32_t taban, int32_t aci, int32_t r)
{
    int32_t v = (int32_t)((uint32_t)sub_40d710(aci) * (uint32_t)r);
    return taban + v / 1024;
}

/* 0x40d850: yüzeye (x1,y1)-(x2,y2) çizgisi (Bresenham benzeri) */
void sub_40d850(DDSurf *s, int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t renk)
{
    int32_t pitch = s->pitch;               /* GetSurfaceDesc + Lock */
    uint8_t *p = s->px + (intptr_t)((int32_t)((uint32_t)pitch * (uint32_t)y1) + x1);
    int32_t dx = x2 - x1, dy = y2 - y1;
    int32_t sx, sy, e = 0, say;
    uint8_t c = (uint8_t)renk;

    if (dx >= 0) {
        sx = 1;
    } else {
        sx = -1;
        dx = -dx;
    }
    if (dy >= 0) {
        sy = pitch;
    } else {
        sy = -pitch;
        dy = -dy;
    }
    if (dx > dy) {
        if (dx >= 0) {
            say = dx + 1;
            do {
                e += dy;
                *p = c;
                if (e > dx) {
                    e -= dx;
                    p += sy;
                }
                p += sx;
            } while (--say != 0);
        }
    } else {
        if (dy >= 0) {
            say = dy + 1;
            do {
                e += dx;
                *p = c;
                if (e > 0) {                  /* ÖZGÜN HATA: burada e > dy olmalıydı */
                    e -= dy;
                    p += sx;
                }
                p += sy;
            } while (--say != 0);
        }
    }
    /* Unlock */
}

/* 0x40d990: yüzeyde dikdörtgeni renkle doldurur (Blt COLORFILL) */
void sub_40d990(DDSurf *s, int32_t l, int32_t t, int32_t r, int32_t b, int32_t renk)
{
    DDRect rc;
    rc.left = l; rc.top = t; rc.right = r; rc.bottom = b;
    dds_blt(s, &rc, NULL, NULL, 0x400, (uint8_t)renk);
}

/* 0x40d9f0: dosyayı okur; ayir != 0 ise malloc'lu tampon, değilse verilen tampona; hata 0 */
void *sub_40d9f0(const char *ad, void *tampon, int32_t ayir)
{
    size_t boy = 0;
    void *veri = plat_load_file(ad, &boy);       /* CreateFileA */
    if (veri == NULL) {
        /* Özgün ikinci deneme "..\\" + ad; önek atıldığı için aynı dosyadır. */
        return NULL;
    }
    if (ayir != 0) {
        tampon = malloc((size_t)(uint32_t)boy);
        if (tampon == NULL) {
            free(veri);
            return NULL;
        }
    }
    memcpy(tampon, veri, boy);                   /* ReadFile */
    free(veri);
    return tampon;
}

/* 0x40db20: milisaniye zamanlayıcı (0x435cf8 ise QueryPerformanceCounter, değilse timeGetTime) */
uint32_t sub_40db20(void)
{
    if (D32(0x435cf8) != 0) {
        if (DU32(0x435d00) == 0) {
            uint64_t f = plat_perf_freq();
            if (f == 0)
                return plat_ticks_ms();
            DU32(0x435d00) = (uint32_t)f / 1000u;
        }
        /* ÖZGÜN HATA: sayacın yalnız alt 32 biti bölünür */
        return (uint32_t)plat_perf_counter() / DU32(0x435d00);
    }
    return plat_ticks_ms();
}

/* 0x40db80: t'den beri sure ms geçti mi (ya da saat geri gitti mi) */
int32_t sub_40db80(uint32_t t, uint32_t sure)
{
    uint32_t simdi = sub_40db20();
    if (simdi < t)
        return 1;
    return simdi < t + sure ? 0 : 1;
}

/* 0x40dba0: GetVersionExA; Windows 95 (platform 1) değilse yüksek çözünürlüklü sayaç */
void sub_40dba0(void)
{
    uint32_t platform = 1;                       /* VER_PLATFORM_WIN32_WINDOWS (Windows 95) */
    D32(0x435cf8) = platform != 1;
}

/* 0x40dbe0: DirectDrawCreate thunk'ı */
int32_t sub_40dbe0(void *guid, void **out, void *outer)
{
    (void)guid; (void)outer;
    *out = dx_ddraw();
    return 0;
}

/* 0x40dbe6: DirectSoundCreate thunk'ı (IDirectSound için boş olmayan işaret) */
int32_t sub_40dbe6(void *guid, void **out, void *outer)
{
    (void)guid; (void)outer;
    *out = &p7_dsound_tag;
    return 0;
}

/* ------------------------------------------------------------ main */

static int p7_dosya_var(const char *yol)
{
    FILE *f = fopen(yol, "rb");
    if (!f)
        return 0;
    fclose(f);
    return 1;
}

/* dizin içinde DXBALL.EXE'yi harf duyarsız bulur; tam yolu yol'a yazar */
static int p7_exe_bul(const char *dizin, char *yol, size_t n)
{
    snprintf(yol, n, "%s/DXBALL.EXE", dizin);
    if (p7_dosya_var(yol))
        return 1;
#ifndef _WIN32
    {
        DIR *d = opendir(dizin);
        struct dirent *e;
        if (!d)
            return 0;
        while ((e = readdir(d)) != NULL) {
            if (strcasecmp(e->d_name, "DXBALL.EXE") == 0) {
                snprintf(yol, n, "%s/%s", dizin, e->d_name);
                closedir(d);
                return 1;
            }
        }
        closedir(d);
    }
#endif
    return 0;
}

/* Kendiliğinden aramada yalnız gerçek oyun dosyası kabul edilir: Windows'ta programımızın
 * adı (dxball.exe) harf duyarsız DXBALL.EXE ile aynı, kendini bulmasın. */
static int p7_oyun_exe_bul(const char *dizin, char *yol, size_t n)
{
    if (!p7_exe_bul(dizin, yol, n)) return 0;
    FILE *f = fopen(yol, "rb");
    long boy = -1;
    if (f) { fseek(f, 0, SEEK_END); boy = ftell(f); fclose(f); }
    return mem_exe_tanidik_boy(boy);
}

/* Ek özellikler, sunulan her kareden hemen önce: giriş bayrakları (kararmaya uyar) ve top ışığı */
static void p7_kare_oncesi(void)
{
    if (getenv("DXB_PILOT") && D32(0x431fd0) == 1) {   /* sınama: imleç düşen en alttaki topu izler */
        DXTop *b = NULL;
        for (DXTop *t = (DXTop *)PSLOT(0x431c24); t; t = t->next)
            if (!b || (t->vy > 0) * 1000 + t->y > (b->vy > 0) * 1000 + b->y) b = t;
        if (b) plat_set_cursor(b->x + 5 + (int)(sinf(plat_ticks_ms() / 700.f) * 26), 300);
    }
    giris_bayrak_kare(DU32(0x431fd0) == 4);
    light_frame();
}

/* WinMain (0x40d010) yerine giriş noktası */
int main(int argc, char **argv)
{
    char dizin[1024] = "";
    char exe[1200];
    Ayarlar ay;
    int pencere = 0, ingilizce = 0, ozgun_esc = 0, hemen = 0;
    const char *katman[DIL_SAY] = { NULL };
    int i, sonuc;

    {   /* RecompLauncher: --prepare / --identify (ek_hazirla.c) */
        int r = hazirla_komut(argc, argv);
        if (r >= 0) return r;
    }
    if (veri_dizini() && !getenv("DXB_KAYIT_DIZIN")) {   /* {data} varsa kayıtlar oraya (launcher kuralı) */
        plat_set_kayit_dizini(veri_kayit_dizini());
    }
    /* 0.1.0'daki Türkçe kayıt adlarını İngilizceye taşı (global sürüm, Launcher kayıt listesi) */
    plat_save_tasi("ayarlar.ini", "settings.ini");
    plat_save_tasi("devam.ini", "continue.ini");
    plat_save_tasi("oyun_yolu.txt", "game_path.txt");
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--pencere") == 0)
            pencere = 1;
        else if (strcmp(argv[i], "--ingilizce") == 0)
            ingilizce = 1;
        else if (strcmp(argv[i], "--ozgun-esc") == 0)
            ozgun_esc = 1;
        else if (strcmp(argv[i], "--hemen") == 0)
            hemen = 1;                         /* ayar ekranını atla */
        else if (argv[i][0] != '-' && !dizin[0])
            snprintf(dizin, sizeof dizin, "%s", argv[i]);
    }

    if (dizin[0]) {
        if (!p7_exe_bul(dizin, exe, sizeof exe)) {
            fprintf(stderr, "DX-Ball: '%s' klasöründe DXBALL.EXE bulunamadı.\n", dizin);
            return 1;
        }
    } else {
        /* önce {data}/game (RecompLauncher hazırlığı), sonra programın yanı, sonra çalışma klasörü */
        int bulundu = 0;
        if (veri_dizini()) {
            snprintf(dizin, sizeof dizin, "%s/game", veri_dizini());
            bulundu = p7_oyun_exe_bul(dizin, exe, sizeof exe);
            if (!bulundu) dizin[0] = 0;
        }
        if (!bulundu && argc > 0 && argv[0]) {
            const char *s1 = strrchr(argv[0], '/'), *s2 = strrchr(argv[0], '\\');
            const char *son = s1 > s2 ? s1 : s2;
            if (son) {
                size_t k = (size_t)(son - argv[0]);
                if (k >= sizeof dizin)
                    k = sizeof dizin - 1;
                memcpy(dizin, argv[0], k);
                dizin[k] = 0;
                if (k == 0)
                    strcpy(dizin, "/");
                bulundu = p7_oyun_exe_bul(dizin, exe, sizeof exe);
            }
        }
        if (!bulundu) {
            strcpy(dizin, ".");
            bulundu = p7_oyun_exe_bul(dizin, exe, sizeof exe);
        }
        if (!bulundu) {   /* daha önce seçilmiş oyun klasörü (kayıt klasöründe game_path.txt) */
            FILE *f = plat_fopen_save("game_path.txt", "r");
            if (f) {
                if (fgets(dizin, sizeof dizin, f)) {
                    dizin[strcspn(dizin, "\r\n")] = 0;
                    bulundu = dizin[0] && p7_oyun_exe_bul(dizin, exe, sizeof exe);
                }
                fclose(f);
            }
        }
        if (!bulundu && !getenv("DXB_OTO")) {   /* ilk açılış: oyuncuya seçtir (.app paketi bu yoldan açılır) */
            const char *bilgi =
                "DX-Ball RE, DX-Ball'un kendi dosyalarıyla çalışır (1.07 ya da 1.09).\n"
                "Sonraki pencerede DXBALL.EXE'nin bulunduğu klasörü seçin.\n\n"
                "DX-Ball RE runs on your own copy of DX-Ball (1.07 or 1.09).\n"
                "In the next window, choose the folder that contains DXBALL.EXE.";
            while (!bulundu && plat_mesaj("DX-Ball RE", bilgi, 0)) {
                if (!plat_klasor_sec(dizin, sizeof dizin)) break;
                bulundu = p7_oyun_exe_bul(dizin, exe, sizeof exe);
                if (!bulundu)
                    bilgi = "Seçilen klasörde DXBALL.EXE yok. Tekrar deneyin.\n\n"
                            "DXBALL.EXE was not found in that folder. Please try again.";
            }
            if (bulundu) {
                FILE *f = plat_fopen_save("game_path.txt", "w");
                if (f) { fprintf(f, "%s\n", dizin); fclose(f); }
            }
        }
        if (!bulundu) {
            fprintf(stderr,
                    "DX-Ball: DXBALL.EXE bulunamadı.\n"
                    "Kullanım: %s [oyun klasörü] [--pencere] [--ingilizce] [--ozgun-esc] [--hemen]\n"
                    "Oyun klasörü, DX-Ball'un (1.07 ya da 1.09) kurulu olduğu (DXBALL.EXE ve veri dosyalarının\n"
                    "bulunduğu) klasördür. Verilmezse programın yanına ve çalışma klasörüne bakılır.\n",
                    argc > 0 && argv[0] ? argv[0] : "dxball");
            return 1;
        }
    }

    plat_set_data_dir(dizin);
    {
        /* Çeviri katmanları: programın yanında "tr" "fr" "es"; proje düzeninde Türkçe ceviri/veri,
         * ötekiler ceviri/diller/<dil> (../../, ../ ya da çalışma klasörüne göre) */
        /* Windows derlemesi build/Release, Mac derlemesi build-mac altında: ikisi de denenir */
        static char kat[1024], aday[DIL_SAY][4][1024];
        const char *taban = plat_base_path();
        if (!taban) taban = "";
        for (int d = 1; d < DIL_SAY; d++) {
            const char *kod = DIL_KOD[d];
            char proje[64];
            if (d == DIL_TR) snprintf(proje, sizeof proje, "ceviri/veri");
            else snprintf(proje, sizeof proje, "ceviri/diller/%s", kod);
            snprintf(aday[d][0], sizeof aday[d][0], "%s%s", taban, kod);
            snprintf(aday[d][1], sizeof aday[d][1], "%s../../%s", taban, proje);
            snprintf(aday[d][2], sizeof aday[d][2], "%s../%s", taban, proje);
            snprintf(aday[d][3], sizeof aday[d][3], "%s", proje);
            for (int k = 0; k < 4; k++) {
                snprintf(kat, sizeof kat, "%s/METINLER.TXT", aday[d][k]);
                FILE *t = fopen(kat, "rb");
                if (t) { fclose(t); katman[d] = aday[d][k]; break; }
            }
        }
    }
    if (mem_load_exe(exe) < 0) {
        fprintf(stderr, "DX-Ball: %s yüklenemedi: %s\n"
                        "Bu program DX-Ball 1.07 ya da 1.09 sürümünün DXBALL.EXE dosyasıyla çalışır.\n",
                exe, mem_error());
        if (!getenv("DXB_OTO")) {
            char m[1600];
            snprintf(m, sizeof m, "%s\n%s\n\nBu program DX-Ball 1.07 ya da 1.09 ile çalışır.\n"
                                  "This program works with DX-Ball 1.07 or 1.09.", exe, mem_error());
            plat_save_sil("game_path.txt");   /* sonraki açılışta yeniden sorulsun */
            plat_mesaj("DX-Ball RE", m, 1);
        }
        return 1;
    }
    {   /* yazılım sentezleyicinin ses bankası: programın yanında, ya da proje düzeninde ucuncu/ altında */
        static char sf[4][1024];
        const char *taban = plat_base_path();
        snprintf(sf[0], sizeof sf[0], "%sGeneralUser-GS.sf2", taban ? taban : "");
        snprintf(sf[1], sizeof sf[1], "%s../../ucuncu/generaluser-gs/GeneralUser-GS.sf2", taban ? taban : "");
        snprintf(sf[2], sizeof sf[2], "%s../ucuncu/generaluser-gs/GeneralUser-GS.sf2", taban ? taban : "");
        snprintf(sf[3], sizeof sf[3], "ucuncu/generaluser-gs/GeneralUser-GS.sf2");
        for (int k = 0; k < 4 && !g_ses_bankasi; k++) {
            FILE *t = fopen(sf[k], "rb");
            if (t) { fclose(t); g_ses_bankasi = sf[k]; }
        }
    }
    /* Ayarlar: kayıt klasöründeki ayarlar.ini, komut satırı seçenekleri üstün gelir */
    ayarlar_oku(&ay);
    if (pencere) ay.tam_ekran = 0;
    if (getenv("DXB_DIL"))   /* sınama: dil kodu (en, tr, fr, es) */
        for (int d = 0; d < DIL_SAY; d++) if (!strcmp(getenv("DXB_DIL"), DIL_KOD[d])) ay.dil = d;
    for (int d = 1; d < DIL_SAY; d++)   /* çeviri dosyaları oyuncunun kopyasından */
        katman[d] = katman[d] && !ingilizce ? katman_hazirla(DIL_KOD[d], katman[d], dizin) : NULL;
    if (ingilizce || ay.dil < 0 || ay.dil >= DIL_SAY || !katman[ay.dil]) ay.dil = DIL_EN;
    if (ozgun_esc) ay.esc = 0;
    boards_scan(plat_base_path());
    if (getenv("DXB_BOARDS")) snprintf(ay.boards, sizeof ay.boards, "%s", getenv("DXB_BOARDS"));   /* sınama */
    if (getenv("DXB_LIGHT")) ay.light = atoi(getenv("DXB_LIGHT")) != 0;                            /* sınama */
    {
        static char sd[1200];
        if (veri_dizini()) snprintf(sd, sizeof sd, "%s/screenshots", veri_dizini());
        else snprintf(sd, sizeof sd, "%sscreenshots", plat_kayit_dizini() ? plat_kayit_dizini() : "");
        plat_set_screenshot_dir(sd);
    }
    if (getenv("DXB_CRT")) ay.crt = atoi(getenv("DXB_CRT")) != 0;   /* sınama: açılış ekranından önce */
    plat_set_yan_sus(ay.yan);
    if (plat_init("DX-Ball RE", ay.tam_ekran) != 0) {
        fprintf(stderr, "DX-Ball: görüntü/ses sistemi başlatılamadı.\n");
        return 1;
    }
    plat_set_crt(ay.crt); snd_ana_duzey(ay.ses); mus_duzey(ay.muzik);
    if (!hemen) {
        int secim = baslangic_ekrani(&ay, katman);
        if (secim == 0) { plat_shutdown(); return 0; }
        if (secim == 2) devam_sec(1);
        if (!getenv("DXB_OTO")) ayarlar_yaz(&ay);   /* otomatik sınama gerçek ayarları bozmasın */
    }
    if (ay.dil != DIL_EN && katman[ay.dil]) { plat_set_overlay_dir(katman[ay.dil]); ceviri_yukle(); }
    esc_menu_etkin(ay.esc);
    boards_select(ay.boards);          /* devam seçildiyse kaydın paketi (baslangic_ekrani ayarladı) */
    light_enable(ay.light);
    plat_set_frame_hook(p7_kare_oncesi);
    plat_set_yan_sus(ay.yan); plat_set_crt(ay.crt); snd_ana_duzey(ay.ses); mus_duzey(ay.muzik);
    /* CRT filtresi görüntüyle birlikte sesi de eskitir: açıkken müzik yazılım sentezleyiciyle
     * (GeneralUser GS) çalınır ve efektlerle birlikte eski TV hoparlörü filtresinden geçer;
     * kapalıyken her şey özgün (sistemin MIDI sentezleyicisi, filtre yok). */
    ay.sentez = ay.tv_ses = ay.crt;
#if !defined(_WIN32) && !defined(__APPLE__)
    /* Linux: sistemde hazır bir General MIDI sentezleyici yok; müzik her zaman yazılım
     * sentezleyiciyle çalar (CRT kapalıyken filtresiz). */
    ay.sentez = 1;
#endif
    if (getenv("DXB_SENTEZ")) ay.sentez = atoi(getenv("DXB_SENTEZ")) != 0;   /* sınama */
    if (getenv("DXB_TV_SES")) ay.tv_ses = atoi(getenv("DXB_TV_SES")) != 0;  /* sınama */
    /* müzik tarzı: ORİJİNAL = sistem MIDI; YENİ = yazılım sentezleyici; ESKİ TV = yazılım + hoparlör filtresi */
    if (ay.sentez && g_ses_bankasi && mus_sentezleyici(1, g_ses_bankasi) != 0) {
        fprintf(stderr, "DX-Ball: ses bankası yüklenemedi (%s); sistemin MIDI sentezleyicisi kullanılıyor.\n", g_ses_bankasi);
        ay.sentez = 0;
    }
    snd_tv_filtresi(ay.tv_ses);   /* ses bankası yoksa da efektler filtrelenir */

    /* Özgünde 0x434998 (pencere kipi) hiçbir yerde yazılmaz: oyun her zaman
     * 40c810 tam ekran yolunu izler. --pencere yalnız platform penceresini seçer. */
    /* CRT girişi (0x40eaa0) WinMain'den önce _initterm ile C++ statik
     * başlatıcılarını (0x416004 tablosu) çalıştırır. */
    p2_ilklendir();
    sonuc = sub_40d010(NULL, NULL, "", 1 /* SW_SHOWNORMAL */);

    plat_shutdown();
    return sonuc;
}
