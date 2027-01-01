#include "oyun.h"

/*
 * p1: 0x401000-0x402c80
 *   - kirli dikdörtgen listeleri:
 *       0x424430/0x424434  iki listenin sayaçları (0x42c13c hangisinin geçerli olduğunu seçer)
 *       0x424438 + (liste + i*2)*16  iç içe geçmiş iki liste, 1000'er RECT
 *       0x41c730 + i*16, sayaç 0x42c138: pencere kipinde ekrana kopyalanacak 2000 RECT
 *       0x41a7e8 + i*4: sıralama anahtarları (sol + üst)
 *   - 0x41c728 hedef yüzey, 0x41a7e0 arka plan yüzeyi (ikisi de gösterici yuvası)
 *   - sprite tablosu PSLOT(0x433d18 + (no + kip*262)*4): p7_sistem.h'deki P7Sprite
 *   - MIDI: PSLOT(0x42c144) -> P1Muzik; .MDS çözümlemesi korunur, çalma mus_* ile
 *   - palet: 0x42c148 geçerli (256 x r,g,b,bayrak), 0x42c548 hedef palet
 */

/* ------------------------------------------------------------ yardımcılar */

int p1_palet_kirli = 0;

static uint32_t p1_u32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }

/* IDirectDrawPalette::SetEntries(0, ilk, say, &palet) */
void p1_palet_yaz(int32_t ilk, int32_t say, uint32_t adres)
{
    plat_set_palette(ilk, say, DPTR(adres));
    p1_palet_kirli = 1;
}

/* IDirectDraw::WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN, 0).
 * Palet değiştiyse ekranı basarak bekle (plat_present dikey eşzamanlı);
 * değişmediyse 60 Hz'lik bir sonraki sınıra kadar zamanlayıcıyla bekle. */
void p1_dikey_bosluk_bekle(void)
{
    if (p1_palet_kirli) {
        p1_palet_kirli = 0;
        dx_present();
        return;
    }
    uint64_t f = plat_perf_freq();
    uint64_t donem = f / 60;
    if (donem == 0) { plat_sleep_ms(16); return; }
    uint64_t t = plat_perf_counter();
    uint64_t hedef = (t / donem + 1) * donem;
    while ((t = plat_perf_counter()) < hedef) {
        uint64_t ms = (hedef - t) * 1000 / f;
        if (ms > 1) plat_sleep_ms((uint32_t)(ms - 1));
    }
}

/* geçerli listeye (0x42c13c) ekle */
void p1_gecerli_ekle(int32_t l, int32_t t, int32_t r, int32_t b)
{
    int32_t idx = D32(0x42c13c);
    int32_t c = D32(0x424430 + idx * 4);
    if (c < 0x3e8) {
        uint32_t a = 0x424438 + (uint32_t)((idx + c * 2) << 4);
        D32(0x424430 + idx * 4) = c + 1;
        D32(a) = l; D32(a + 4) = t; D32(a + 8) = r; D32(a + 0xc) = b;
    }
}

/* öbür listeye (1 - 0x42c13c) ekle: yalnız sayfa çevirmeli tam ekranda */
void p1_diger_ekle(int32_t l, int32_t t, int32_t r, int32_t b)
{
    if (D32(0x417a04) != 0) return;
    if (D32(0x4179fc) <= 0) return;
    if (D32(0x4349c8) != 0) return;
    int32_t idx = D32(0x42c13c);
    uint32_t sa = 0x424434 - (uint32_t)(idx * 4);
    int32_t c = D32(sa);
    if (c < 0x3e8) {
        uint32_t a = 0x424448 + (uint32_t)((c * 2 - idx) << 4);
        D32(sa) = c + 1;
        D32(a) = l; D32(a + 4) = t; D32(a + 8) = r; D32(a + 0xc) = b;
    }
}

/* pencere kipinde ekrana kopyalanacak listeye ekle */
void p1_ekran_ekle(int32_t l, int32_t t, int32_t r, int32_t b)
{
    if (D32(0x4349c8) != 1) return;
    int32_t c = D32(0x42c138);
    if (c < 0x7d0) {
        uint32_t a = 0x41c730 + (uint32_t)(c << 4);
        D32(0x42c138) = c + 1;
        D32(a) = l; D32(a + 4) = t; D32(a + 8) = r; D32(a + 0xc) = b;
    }
}

/* birincil yüzeye Blt: clipper bağlıysa kırpmalı */
static void p1_birincil_blt(const DDRect *rc)
{
    DDSurf *dst = (DDSurf *)PSLOT(0x4349ac);
    DDSurf *src = (DDSurf *)PSLOT(0x4349b0);
    if (PSLOT(0x4349bc) != NULL)
        dds_blt_clipped(dst, rc, src, rc, DDBLT_WAIT);
    else
        dds_blt(dst, rc, src, rc, DDBLT_WAIT, 0);
}

/* ------------------------------------------------------ dikdörtgen listeleri */

/* 0x401000: tüm dikdörtgen listelerini ve sayaçlarını sıfırlar */
void sub_401000(void)
{
    memset(DPTR(0x424438), 0, 0x42c138 - 0x424438);
    /* 0x41c730'daki ilk RECT sıfırlanıp rep movsd ile ileri doğru çoğaltılıyor */
    memset(DPTR(0x41c730), 0, 0x424430 - 0x41c730);
    D32(0x424430) = 0;
    D32(0x424434) = 0;
    D32(0x42c13c) = 0;
    D32(0x42c138) = 0;
}

/* 0x401080: sprite'ı renk anahtarıyla hedef yüzeye kopyalar, kirli listelere ekler */
void sub_401080(int32_t sprite, int32_t x, int32_t y)
{
    const P7Sprite *spr = P7_SPRITE(D32(0x434968), sprite);   /* 0x433d18 + (sprite + kip*262)*4 */
    int32_t r = spr->w + x;
    int32_t b = spr->h + y;
    dds_bltfast((DDSurf *)PSLOT(0x41c728), x, y, spr->surf, &spr->rect,
                DDBLTFAST_SRCCOLORKEY | DDBLTFAST_WAIT);
    p1_gecerli_ekle(x, y, r, b);
    p1_ekran_ekle(x, y, r, b);
}

/* 0x401140: sprite'ı renk anahtarı olmadan kopyalar, kirli listelere ekler */
void sub_401140(int32_t sprite, int32_t x, int32_t y)
{
    const P7Sprite *spr = P7_SPRITE(D32(0x434968), sprite);
    int32_t r = spr->w + x;
    int32_t b = spr->h + y;
    dds_bltfast((DDSurf *)PSLOT(0x41c728), x, y, spr->surf, &spr->rect, DDBLTFAST_WAIT);
    p1_gecerli_ekle(x, y, r, b);
    p1_ekran_ekle(x, y, r, b);
}

/* 0x401200: dikdörtgeni geçerli listeye (ve pencere kipinde ekran listesine) ekler */
void sub_401200(int32_t sol, int32_t ust, int32_t sag, int32_t alt)
{
    p1_gecerli_ekle(sol, ust, sag, alt);
    p1_ekran_ekle(sol, ust, sag, alt);
}

/* 0x401280: arka plandan hedef yüzeye dikdörtgen kopyalar, öbür listeye ve ekran listesine ekler */
void sub_401280(int32_t sol, int32_t ust, int32_t sag, int32_t alt)
{
    DDRect rc = { sol, ust, sag, alt };
    dds_blt((DDSurf *)PSLOT(0x41c728), &rc, (DDSurf *)PSLOT(0x41a7e0), &rc, DDBLT_WAIT, 0);
    p1_diger_ekle(sol, ust, sag, alt);
    p1_ekran_ekle(sol, ust, sag, alt);
}

/* 0x401350: dikdörtgeni geçerli, öbür ve ekran listelerine ekler */
void sub_401350(int32_t sol, int32_t ust, int32_t sag, int32_t alt)
{
    p1_gecerli_ekle(sol, ust, sag, alt);
    p1_diger_ekle(sol, ust, sag, alt);
    p1_ekran_ekle(sol, ust, sag, alt);
}

/* 0x401430: geçerli listedeki dikdörtgenleri arka plandan hedef yüzeye geri yükler, listeyi boşaltır */
void sub_401430(void)
{
    int32_t i;
    if (D32(0x43499c) == 1) {
        for (i = 0; i <= D32(0x424430 + D32(0x42c13c) * 4) - 1; i++) {
            uint32_t a = 0x424438 + (uint32_t)((D32(0x42c13c) + i * 2) << 4);
            if (D32(a + 4) > 0x1e0) continue;
            if (D32(a + 0xc) < 0) continue;
            if (D32(a) > 0x280) continue;
            if (D32(a + 8) < 0) continue;
            if (D32(a + 4) < 0) D32(a + 4) = 0;
            if (D32(a + 0xc) > 0x1e0) D32(a + 0xc) = 0x1e0;
            if (D32(a) < 0) D32(a) = 0;
            if (D32(a + 8) > 0x280) D32(a + 8) = 0x280;
            dds_blt((DDSurf *)PSLOT(0x41c728), (const DDRect *)DPTR(a),
                    (DDSurf *)PSLOT(0x41a7e0), (const DDRect *)DPTR(a), DDBLT_WAIT, 0);
            p1_ekran_ekle(D32(a), D32(a + 4), D32(a + 8), D32(a + 0xc));
        }
    } else {
        for (i = 0; i <= D32(0x424430 + D32(0x42c13c) * 4) - 1; i++) {
            uint32_t a = 0x424438 + (uint32_t)((D32(0x42c13c) + i * 2) << 4);
            dds_bltfast((DDSurf *)PSLOT(0x41c728), D32(a), D32(a + 4),
                        (DDSurf *)PSLOT(0x41a7e0), (const DDRect *)DPTR(a), DDBLTFAST_WAIT);
            p1_ekran_ekle(D32(a), D32(a + 4), D32(a + 8), D32(a + 0xc));
        }
    }
    D32(0x424430 + D32(0x42c13c) * 4) = 0;
}

/* 0x401630: arka plan (kaynak) yüzeyini seçer */
void sub_401630(DDSurf *kaynak)
{
    PSLOT(0x41a7e0) = kaynak;
}

/* 0x401640: çizim hedef yüzeyini seçer */
void sub_401640(DDSurf *hedef)
{
    PSLOT(0x41c728) = hedef;
}

/* 0x401650: kareyi bitirir: tam ekranda kare zamanını bekleyip Flip, pencerede kirli dikdörtgenleri kopyalar */
void sub_401650(void)
{
    {
        static uint64_t s_menu_next = 0;
        uint64_t freq = plat_perf_freq();
        uint64_t per = freq / 60;
        uint64_t now = plat_perf_counter();
        if (s_menu_next == 0 || now > s_menu_next + per * 4) s_menu_next = now;
        s_menu_next += per;
        while ((now = plat_perf_counter()) < s_menu_next) {
            uint64_t ms = (s_menu_next - now) * 1000 / freq;
            if (ms > 1) plat_sleep_ms((uint32_t)(ms - 1));
        }
    }
    if (D32(0x4349c8) == 0) {
        uint32_t t = DU32(0x42c140);
        if (t == 0) {
            t = (uint32_t)sub_40db20() + 0x10;
            DU32(0x42c140) = t;
        }
        if (sub_40db80(t, 10) == 0)
            sub_402240(1);
        DU32(0x42c140) = (uint32_t)sub_40db20();
        for (;;) {
            int32_t hr;
            dx_flip();              /* IDirectDrawSurface::Flip(0, 0) */
            hr = DD_OK;
            if (hr == DD_OK) break;
            if (hr == (int32_t)0x887601c2) sub_40aaa0();   /* DDERR_SURFACELOST */
            if (hr == (int32_t)0x8876021c) continue;       /* DDERR_WASSTILLDRAWING */
            return;
        }
        D32(0x42c13c) = 1 - D32(0x42c13c);
        if (D32(0x4349c0) == 0)
            sub_402240(1);
        return;
    }
    sub_402240(1);
    sub_401700();
}

/* 0x401700: ekran listesini sıralar, çakışanları birleştirir, arka tampondan birincil yüzeye kopyalar */
void sub_401700(void)
{
    int32_t say = D32(0x42c138);
    int32_t i;
    for (i = 0; i <= say - 1; i++)
        D32(0x41a7e8 + i * 4) = D32(0x41c730 + i * 16 + 4) + D32(0x41c730 + i * 16);
    if (say > 0) {
        int32_t k, j;
        sub_401930(0, say - 1);
        say = D32(0x42c138);
        j = 0;
        for (k = 1; k <= say - 1; k++) {
            uint32_t c = 0x41c730 + (uint32_t)(j * 16);
            uint32_t n = 0x41c730 + (uint32_t)(k * 16);
            if (sub_40d5e0(D32(c), D32(c + 4), D32(c + 8) + 1, D32(c + 0xc) + 1,
                           D32(n), D32(n + 4), D32(n + 8), D32(n + 0xc)) != 0) {
                if (D32(c) >= D32(n)) D32(c) = D32(n);
                if (D32(c + 4) >= D32(n + 4)) D32(c + 4) = D32(n + 4);
                if (D32(c + 8) <= D32(n + 8)) D32(c + 8) = D32(n + 8);
                if (D32(c + 0xc) <= D32(n + 0xc)) D32(c + 0xc) = D32(n + 0xc);
                D32(n + 4) = 0x270f;
            } else {
                j = k;
            }
            say = D32(0x42c138);
        }
    }
    if (D32(0x43499c) == 1) {
        for (i = 0; i <= say - 1; i++) {
            uint32_t a = 0x41c730 + (uint32_t)(i * 16);
            if (D32(a + 4) == 0x270f) continue;
            if (D32(a + 4) > 0x1e0) continue;
            if (D32(a + 0xc) < 0) continue;
            if (D32(a) > 0x280) continue;
            if (D32(a + 8) < 0) continue;
            if (D32(a + 4) < 0) D32(a + 4) = 0;
            if (D32(a + 0xc) > 0x1e0) D32(a + 0xc) = 0x1e0;
            if (D32(a) < 0) D32(a) = 0;
            if (D32(a + 8) > 0x280) D32(a + 8) = 0x280;
            p1_birincil_blt((const DDRect *)DPTR(a));
            say = D32(0x42c138);
        }
    } else {
        for (i = 0; i <= say - 1; i++) {
            uint32_t a = 0x41c730 + (uint32_t)(i * 16);
            if (D32(a + 4) == 0x270f) continue;
            p1_birincil_blt((const DDRect *)DPTR(a));
            say = D32(0x42c138);
        }
    }
    D32(0x42c138) = 0;
    /* birincil yüzeye yazılan özgünde anında görünür: pencere kipinde ekrana bas */
    dx_present();
}

/* 0x401930: ekran listesini [bas, son] aralığında anahtara göre seçmeli sıralar */
void sub_401930(int32_t bas, int32_t son)
{
    int32_t i, j, m;
    for (i = bas; i <= son - 1; i++) {
        m = i;
        for (j = i; j <= son; j++)
            if (D32(0x41a7e8 + j * 4) < D32(0x41a7e8 + m * 4)) m = j;
        if (m > i) {
            int32_t t = D32(0x41a7e8 + m * 4);
            uint8_t r[16];
            D32(0x41a7e8 + m * 4) = D32(0x41a7e8 + i * 4);
            D32(0x41a7e8 + i * 4) = t;
            memcpy(r, DPTR(0x41c730 + i * 16), 16);
            memcpy(DPTR(0x41c730 + i * 16), DPTR(0x41c730 + m * 16), 16);
            memcpy(DPTR(0x41c730 + m * 16), r, 16);
        }
    }
}

/* ------------------------------------------------------------ MIDI (.MDS) */

/* MIDIHDR karşılığı (özgünde 0x40 bayt + veri; 64 bitte gösterici alanları büyüdüğü için ayrı tutulur) */
typedef struct P1MidiBaslik {
    uint8_t  *veri;              /* +0x00 lpData */
    uint32_t  boy;               /* +0x04 dwBufferLength */
    uint32_t  kayitli;           /* +0x08 dwBytesRecorded */
    struct P1Mids *kullanici;    /* +0x0c dwUser */
    uint32_t  bayrak;            /* +0x10 dwFlags */
    uint32_t  sonraki;           /* +0x14 lpNext */
} P1MidiBaslik;

/* LocalAlloc(LPTR, 0x24) ile ayrılan akış nesnesi */
typedef struct P1Mids {
    uint32_t  imza;              /* +0x00 'MDSI' (0x4953444d); kapatılınca 'data' */
    uint32_t  zaman_bolumu;      /* +0x04 fmt: dwTimeFormat (PPQN) */
    uint32_t  tampon_azami;      /* +0x08 fmt: cbMaxBuffer */
    uint32_t  fmt_bayrak;        /* +0x0c fmt: dwFlags (bit0: olaylarda akış kimliği yok) */
    P1MidiBaslik *basliklar;     /* +0x10 GlobalAlloc bloğu */
    uint8_t  *tampon_veri;       /*       (ayrı tutulan tampon baytları) */
    int32_t   akis;              /* +0x14 HMIDISTRM (burada: açık ise 1) */
    uint32_t  durum;             /* +0x18 bit0 sıfırlanıyor, bit1 döngü, bit2 duraklatıldı */
    uint32_t  tampon_say;        /* +0x1c */
    int32_t   kuyruk;            /* +0x20 kuyruktaki tampon sayısı */
    /* yeni: mus_play'e verilecek dosya görüntüsü */
    const uint8_t *dosya;
    uint32_t  dosya_boy;
    int       dosya_sahip;
} P1Mids;

/* 0x401d60'a verilen kaynak tanımı */
typedef struct P1Kaynak {
    const uint8_t *kaynak;       /* +0 */
    uint32_t  kaynak_boy;        /* +4 */
    uint32_t  kalan;             /* +8 */
} P1Kaynak;

/* operator new(8) ile ayrılan müzik nesnesi: PSLOT(0x42c144) */
typedef struct P1Muzik {
    void    *mids;               /* +0 */
    int32_t  calisiyor;          /* +4 */
} P1Muzik;

/* 0x401a20: .MDS'yi dosyadan (bayrak 1) ya da bellekten (bayrak 2) açar; 0 başarı */
int32_t sub_401a20(void **cikis, const char *ad, int32_t boy, uint32_t bayrak)
{
    P1Mids *m = NULL;
    uint8_t *veri = NULL;
    size_t vboy = 0;
    int esle = 0;
    int32_t sonuc;
    uint32_t k = bayrak & 3;

    if (k == 0 || k == 3) { sonuc = 4; goto son; }
    m = (P1Mids *)calloc(1, sizeof(P1Mids));     /* LocalAlloc(LPTR, 0x24) */
    if (m == NULL) { sonuc = 1; goto son; }
    m->imza = 0x4953444d;
    m->akis = 0;
    m->kuyruk = 0;
    if (!(bayrak & 2)) {
        esle = 1;
        /* CreateFileA + GetFileSize + CreateFileMapping + MapViewOfFile */
        veri = (uint8_t *)plat_load_file(ad, &vboy);
        if (veri == NULL) { sonuc = 2; goto son; }
        sonuc = sub_401b60(m, veri, (uint32_t)vboy);
        if (sonuc == 0) {
            m->dosya = veri; m->dosya_boy = (uint32_t)vboy; m->dosya_sahip = 1;
            veri = NULL;
        }
    } else {
        sonuc = sub_401b60(m, (const uint8_t *)ad, (uint32_t)boy);
        if (sonuc == 0) {
            m->dosya = (const uint8_t *)ad; m->dosya_boy = (uint32_t)boy; m->dosya_sahip = 0;
        }
    }
son:
    if (sonuc != 0) {
        if (m != NULL) free(m);                  /* LocalFree */
    } else {
        *cikis = m;
    }
    if (esle && veri != NULL) free(veri);        /* UnmapViewOfFile + CloseHandle */
    return sonuc;
}

/* 0x401b60: RIFF MIDS görüntüsünü doğrular, akış tamponlarını kurar; 0 başarı, 1 bellek, 3 bozuk */
int32_t sub_401b60(void *mv, const uint8_t *veri, uint32_t boy)
{
    P1Mids *m = (P1Mids *)mv;
    int32_t sonuc = 0;
    uint32_t kalan = boy;
    const uint8_t *p;
    uint32_t n, kac;
    P1MidiBaslik *h;
    uint8_t *tv;

    m->basliklar = NULL;
    m->tampon_veri = NULL;
    if (kalan < 0xc) goto bozuk;
    if (p1_u32(veri) != 0x46464952) goto bozuk;            /* 'RIFF' */
    p = veri + 8;
    if (p1_u32(p) != 0x5344494d) goto bozuk;               /* 'MIDS' */
    kalan -= 8;
    if (kalan < p1_u32(veri + 4)) goto bozuk;
    kalan -= 4;
    p += 4;
    if (kalan < 8) goto bozuk;
    if (p1_u32(p) != 0x20746d66) goto bozuk;               /* 'fmt ' */
    n = p1_u32(p + 4);
    if (n > kalan) goto bozuk;
    if (n < 0xc) goto bozuk;
    p += 8;
    m->zaman_bolumu = p1_u32(p);
    m->tampon_azami = p1_u32(p + 4);
    m->fmt_bayrak = p1_u32(p + 8);
    p += n;
    kalan += 0xfffffff8u - n;   /* ÖZGÜN HATA: n > kalan-8 ise taşar */
    if (kalan < 8) goto bozuk;
    if (p1_u32(p) != 0x61746164) goto bozuk;               /* 'data' */
    n = p1_u32(p + 4);
    if (n > kalan) goto bozuk;
    if (n < 4) goto bozuk;
    m->tampon_say = p1_u32(p + 8);
    kalan -= 0xc;
    p += 0xc;

    /* GlobalAlloc(GMEM_MOVEABLE|GMEM_SHARE, (cbMax + 0x40) * say) + GlobalLock:
     * 0 baytlık taşınabilir blok kilitlenemez (NULL) */
    if ((m->tampon_azami + 0x40) * m->tampon_say == 0) { sonuc = 1; goto son; }
    m->basliklar = (P1MidiBaslik *)calloc(m->tampon_say, sizeof(P1MidiBaslik));
    m->tampon_veri = (uint8_t *)malloc((size_t)m->tampon_say * m->tampon_azami + 1);
    if (m->basliklar == NULL || m->tampon_veri == NULL) {
        free(m->basliklar); free(m->tampon_veri);
        m->basliklar = NULL; m->tampon_veri = NULL;
        sonuc = 1;
        goto son;
    }
    h = m->basliklar;
    tv = m->tampon_veri;
    kac = m->tampon_say;
    if (kac == 0) goto son;
    for (;;) {
        uint32_t cb;
        h->veri = tv;
        h->boy = m->tampon_azami;
        h->bayrak = 0;
        h->kullanici = m;
        h->sonraki = 0;
        if (kalan < 8) goto bozuk;
        /* p+0: dwTickStart (kullanılmıyor) */
        cb = p1_u32(p + 4);
        kalan -= 8;
        p += 8;
        if (cb > m->tampon_azami) goto bozuk;
        if (cb > kalan) goto bozuk;
        if (!(m->fmt_bayrak & 1)) {
            h->kayitli = cb;
            memcpy(h->veri, p, cb);
        } else {
            P1Kaynak k;
            k.kaynak = p;
            k.kaynak_boy = cb;
            k.kalan = cb;
            if (sub_401d60(&k, h) == 0) goto bozuk;
        }
        kalan -= cb;
        p += cb;
        h++;
        tv += m->tampon_azami;
        if (--kac == 0) break;
    }
    goto son;
bozuk:
    sonuc = 3;
son:
    if (sonuc != 0 && m->basliklar != NULL) {
        /* GlobalUnlock + GlobalFree (özgünde +0x10 sıfırlanmıyor) */
        free(m->basliklar);
        free(m->tampon_veri);
        m->basliklar = NULL;
        m->tampon_veri = NULL;
    }
    return sonuc;
}

/* 0x401d60: akış kimliksiz olayları (delta, olay[, veri]) kimlikli biçime genişletip tampona yazar; 1 başarı */
int32_t sub_401d60(void *kv, void *bv)
{
    P1Kaynak *k = (P1Kaynak *)kv;
    P1MidiBaslik *h = (P1MidiBaslik *)bv;
    uint32_t kalan = k->kalan;
    const uint8_t *s = k->kaynak;
    uint32_t yer = h->boy;
    uint8_t *d = h->veri;

    if (kalan & 3) return 0;
    if (kalan == 0) {
        h->kayitli = (uint32_t)(d - h->veri);
        return 1;
    }
    do {
        uint32_t olay, uz, uz4, sifir = 0;
        if (yer < 0xc) return 0;
        memcpy(d, s, 4);            /* delta zaman */
        s += 4;
        d += 4;
        kalan -= 4;
        if (kalan == 0) return 0;
        memcpy(d, &sifir, 4);       /* akış kimliği */
        olay = p1_u32(s);
        d += 4;
        yer -= 8;
        uz = 0;
        if (olay & 0x80000000u) uz = olay & 0xffffff;
        uz4 = (uz + 3) & 0xfffffffcu;
        memcpy(d, &olay, 4);
        d += 4;
        s += 4;
        kalan -= 4;
        yer -= 4;
        if (uz4 != 0) {
            if (uz4 > kalan) return 0;
            if (uz4 > yer) return 0;
            memcpy(d, s, uz4);
        }
        kalan -= uz4;
        d += (uz4 >> 2) << 2;
        s += (uz4 >> 2) << 2;
        yer -= uz4;
    } while (kalan != 0);
    h->kayitli = (uint32_t)(d - h->veri);
    return 1;
}

/* 0x401e40: akışı durdurur, tamponları ve nesneyi bırakır */
int32_t sub_401e40(void *mv)
{
    P1Mids *m = (P1Mids *)mv;
    if (m->imza != 0x4953444d) return 6;
    if (m->akis != 0) sub_402030(m);
    if (m->basliklar != NULL) {
        free(m->basliklar);
        free(m->tampon_veri);
    }
    m->imza = 0x61746164;
    if (m->dosya_sahip) free((void *)m->dosya);
    free(m);                                     /* LocalFree */
    return 0;
}

/* 0x401ea0: akışı açıp çalar ya da duraklatılmışsa sürdürür; bayrak bit0 = döngü */
int32_t sub_401ea0(void *mv, uint32_t bayrak)
{
    P1Mids *m = (P1Mids *)mv;
    int32_t sonuc = 0;
    int acildi = 0;
    int yeni = 0;

    if (m->imza != 0x4953444d) return 6;
    if (m->akis != 0) {
        if (!(m->durum & 4)) return 7;
    } else {
        uint32_t k;
        acildi = 1;
        /* midiStreamOpen(MIDI_MAPPER, geri çağırma 0x4020c0) */
        m->akis = 1;
        /* midiStreamProperty(MIDIPROP_SET|MIDIPROP_TIMEDIV, zaman_bolumu): mus_play dosyadan okur */
        for (k = m->tampon_say; k != 0; k--) {
            /* midiOutPrepareHeader + midiStreamOut */
            m->kuyruk++;
        }
        yeni = 1;
    }
    m->durum &= ~2u;
    if (bayrak & 1) m->durum |= 2;
    m->durum &= ~4u;
    /* midiStreamRestart */
    if (yeni) {
        if (mus_play(m->dosya, m->dosya_boy, (m->durum & 2) != 0) != 0) sonuc = 5;
    } else {
        mus_pause(0);
    }
    if (sonuc != 0 && acildi && m->akis != 0)
        sub_402030(m);
    return sonuc;
}

/* 0x401fe0: akışı duraklatır */
int32_t sub_401fe0(void *mv)
{
    P1Mids *m = (P1Mids *)mv;
    if (m->imza != 0x4953444d) return 6;
    if (m->akis == 0) return 7;
    if (!(m->durum & 4)) {
        mus_pause(1);                            /* midiStreamPause */
        m->durum |= 4;
    }
    return 0;
}

/* 0x402030: akışı sıfırlar ve kapatır */
int32_t sub_402030(void *mv)
{
    P1Mids *m = (P1Mids *)mv;
    uint32_t k;
    if (m->imza != 0x4953444d) return 6;
    if (m->akis == 0) return 7;
    m->durum |= 1;
    mus_stop();                                  /* midiOutReset: her zaman başarılı */
    for (k = m->tampon_say; k != 0; k--) {
        /* midiOutUnprepareHeader */
    }
    /* midiStreamClose */
    m->akis = 0;
    m->durum = 0;
    return 0;
}

/* 0x4020c0: MIDI geri çağırması (MOM_DONE): döngüdeyse tamponu yeniden kuyruğa koyar.
 * Platform katmanı bunu çağırmaz; mus_play döngüyü kendisi yapar. */
void sub_4020c0(uintptr_t akis, uint32_t mesaj, uintptr_t ornek, void *p1, uintptr_t p2)
{
    (void)akis; (void)ornek; (void)p2;
    if (mesaj == 0x3c9) {
        P1MidiBaslik *h = (P1MidiBaslik *)p1;
        P1Mids *m = h->kullanici;
        if ((m->durum & 2) && !(m->durum & 1)) {
            /* midiStreamOut(h): başarılı */
            return;
        }
        m->kuyruk--;
    }
}

/* 0x402100: müzik dosyasını açar (eskisini kapatır); cal != 0 ise döngüyle çalar. 1 başarı */
int32_t sub_402100(const char *ad, int32_t cal)
{
    P1Muzik *mz;
    if (PSLOT(0x42c144) != NULL) sub_402200();
    mz = (P1Muzik *)malloc(sizeof(P1Muzik));     /* operator new(8) */
    PSLOT(0x42c144) = mz;
    if (sub_401a20(&mz->mids, ad, 0, 1) != 0) goto sil;
    mz = (P1Muzik *)PSLOT(0x42c144);
    mz->calisiyor = 0;
    if (cal == 0) return 1;
    if (sub_401ea0(mz->mids, 1) != 0) {
        sub_401e40(((P1Muzik *)PSLOT(0x42c144))->mids);
        goto sil;
    }
    ((P1Muzik *)PSLOT(0x42c144))->calisiyor = 1;
    return 1;
sil:
    free(PSLOT(0x42c144));                       /* operator delete */
    PSLOT(0x42c144) = NULL;
    return 0;
}

/* 0x4021a0: müziği sürdürür */
void sub_4021a0(void)
{
    P1Muzik *mz = (P1Muzik *)PSLOT(0x42c144);
    if (mz == NULL) return;
    if (sub_401ea0(mz->mids, 1) == 0)
        ((P1Muzik *)PSLOT(0x42c144))->calisiyor = 1;
}

/* 0x4021d0: müziği duraklatır */
void sub_4021d0(void)
{
    P1Muzik *mz = (P1Muzik *)PSLOT(0x42c144);
    if (mz == NULL) return;
    if (sub_401fe0(mz->mids) == 0)
        ((P1Muzik *)PSLOT(0x42c144))->calisiyor = 0;
}

/* 0x402200: müziği durdurur ve bırakır */
void sub_402200(void)
{
    if (PSLOT(0x42c144) == NULL) return;
    sub_402030(((P1Muzik *)PSLOT(0x42c144))->mids);
    sub_401e40(((P1Muzik *)PSLOT(0x42c144))->mids);
    free(PSLOT(0x42c144));
    PSLOT(0x42c144) = NULL;
}

/* -------------------------------------------------------- zamanlama, palet */

/* 0x402240: kare sayısı kadar bekler: dikey boşlukla ya da ~17 ms'lik zamanlayıcıyla */
void sub_402240(int32_t kare)
{
    if (D32(0x4349c0) != 0) {
        if (kare <= 0) return;
        do {
            p1_dikey_bosluk_bekle();   /* IDirectDraw::WaitForVerticalBlank(1, 0) */
        } while (--kare != 0);
        return;
    }
    if (kare <= 0) return;
    do {
        uint32_t t = (uint32_t)sub_40db20();
        uint32_t c = DU32(0x4349c4);
        if (t >= c) {
            while (c + 0x11 > t) {
                t = (uint32_t)sub_40db20();
                c = DU32(0x4349c4);
                if (t < c) break;
            }
        }
        DU32(0x4349c4) = (uint32_t)sub_40db20();
    } while (--kare != 0);
}

/* 0x4022b0: iki paleti siyaha çeker, DirectDraw paletini oluşturup birincil yüzeye bağlar */
void sub_4022b0(void)
{
    uint32_t i;
    for (i = 0; i < 0x400; i += 4) {
        D8(0x42c148 + i) = 0;
        D8(0x42c548 + i) = 0;
        D8(0x42c149 + i) = 0;
        D8(0x42c549 + i) = 0;
        D8(0x42c14a + i) = 0;
        D8(0x42c54a + i) = 0;
    }
    /* IDirectDraw::CreatePalette(DDPCAPS_8BIT, 0x42c148, &0x4349b8, 0) */
    PSLOT(0x4349b8) = dx_palette();
    p1_palet_yaz(0, 256, 0x42c148);
    /* başarılı: IDirectDrawSurface::SetPalette(birincil, palet) -> hiçbir şey */
}

/* 0x402320: PCX dosyasının sonundaki 256 renklik paleti geçerli palete okur ve uygular */
void sub_402320(const char *ad)
{
    FILE *f = crt_fopen(ad, (const char *)DPTR(0x416060));
    uint32_t a;
    fseek(f, -0x300, SEEK_END);
    for (a = 0x42c148; a < 0x42c548; a += 4) {
        D8(a) = (uint8_t)getc(f);
        D8(a + 1) = (uint8_t)getc(f);
        D8(a + 2) = (uint8_t)getc(f);
    }
    fclose(f);
    p1_palet_yaz(0, 0x100, 0x42c148);
}

/* 0x4023e0: PCX dosyasının paletini hedef palete (0x42c548) okur */
void sub_4023e0(const char *ad)
{
    FILE *f = crt_fopen(ad, (const char *)DPTR(0x416060));
    uint32_t a;
    fseek(f, -0x300, SEEK_END);
    for (a = 0x42c548; a < 0x42c948; a += 4) {
        D8(a) = (uint8_t)getc(f);
        D8(a + 1) = (uint8_t)getc(f);
        D8(a + 2) = (uint8_t)getc(f);
    }
    fclose(f);
}

/* 0x402490: PCX (RLE, 8 bit) resmini yüzeye (x, y) konumuna çizer; palet 1: uygula, 2: hedef palete oku */
void sub_402490(DDSurf *yuzey, const char *ad, int32_t palet, int32_t x, int32_t y)
{
    uint8_t bas[0x80];
    int32_t gen, yuk, pitch;
    int32_t i, n, toplam, xmax, ymax;
    int32_t xx = x, yy = y, sutun = 0;
    uint8_t *px;
    FILE *f;

    /* GetSurfaceDesc */
    gen = yuzey->w;
    yuk = yuzey->h;
    pitch = yuzey->pitch;
    f = crt_fopen(ad, (const char *)DPTR(0x416060));
    for (i = 0; i < 0x80; i++)
        bas[i] = (uint8_t)getc(f);
    ymax = (int16_t)(bas[0xa] | (bas[0xb] << 8));
    /* Lock: başarılı olana dek */
    px = yuzey->px;
    n = 0;
    xmax = (int16_t)(bas[8] | (bas[9] << 8));
    toplam = (int32_t)((uint32_t)ymax * (uint32_t)xmax);  /* ÖZGÜN: (xmax+1)*(ymax+1) değil */
    if (toplam >= 0) {
        do {
            uint8_t c = (uint8_t)getc(f);
            if (c >= 0xc0) {
                int32_t tekrar = (int32_t)c - 0xc0;
                n += tekrar;
                c = (uint8_t)getc(f);
                if (tekrar > 0) {
                    int32_t ofs = yy * pitch;
                    int32_t k;
                    for (k = tekrar; k != 0; k--) {
                        if (sutun > xmax) {
                            sutun = 0;
                            yy++;
                            ofs += pitch;
                            xx = x;
                        }
                        if (xx < gen && yy < yuk && xx >= 0 && yy >= 0)
                            px[xx + ofs] = c;
                        xx++;
                        sutun++;
                    }
                }
            } else {
                n++;
                if (sutun > xmax) {
                    sutun = 0;
                    yy++;
                    xx = x;
                }
                if (xx < gen && yy < yuk && xx >= 0 && yy >= 0)
                    px[yy * pitch + xx] = c;
                xx++;
                sutun++;
            }
        } while (n <= toplam);
    }
    /* Unlock */
    fclose(f);
    if (palet == 1) sub_402320(ad);
    if (palet == 2) sub_4023e0(ad);
}

/* 0x402710: yüzeyin 640x480'lik alanını tek renkle doldurur */
void sub_402710(DDSurf *yuzey, int32_t renk)
{
    DDRect rc = { 0, 0, 0x280, 0x1e0 };
    dds_blt(yuzey, &rc, NULL, NULL, DDBLT_COLORFILL, (uint8_t)renk);
}

/* 0x402770: palet geçişi; kip 0: [bas,son] siyaha, kip 1: hedef palete (0x42c548); her adımda bekle */
void sub_402770(int32_t bekle, int32_t adim, int32_t bas, int32_t son, int32_t kip)
{
    int32_t i, degisti;
    if (D32(0x434998) == 1) return;
    if (kip == 0) {
        do {
            degisti = 0;
            for (i = bas; i <= son; i++) {
                int32_t ch;
                for (ch = 0; ch < 3; ch++) {
                    uint32_t a = 0x42c148 + (uint32_t)(i * 4) + (uint32_t)ch;
                    uint8_t c = D8(a);
                    if (c != 0) {
                        if (adim > (int32_t)c) D8(a) = 0;
                        else D8(a) = (uint8_t)(c - (uint8_t)adim);
                        degisti = 1;
                    }
                }
            }
            p1_palet_yaz(bas, son - bas + 1, 0x42c148 + (uint32_t)(bas * 4));
            sub_402240(bekle);
        } while (degisti != 0);
    }
    if (kip != 1) return;
    do {
        degisti = 0;
        for (i = bas; i <= son; i++) {
            int32_t ch;
            for (ch = 0; ch < 3; ch++) {
                uint32_t a = 0x42c148 + (uint32_t)(i * 4) + (uint32_t)ch;
                uint8_t c = D8(a);
                uint8_t h = D8(a + 0x400);
                int32_t fark = (int32_t)c - (int32_t)h;
                if (fark < 0) fark = -fark;
                if (c < h) {
                    if (fark < adim) D8(a) = h;
                    else D8(a) = (uint8_t)((uint8_t)adim + c);
                    degisti = 1;
                } else if (c > h) {
                    if (fark < adim) D8(a) = h;
                    else D8(a) = (uint8_t)(c - (uint8_t)adim);
                    degisti = 1;
                }
            }
        }
        p1_palet_yaz(bas, son - bas + 1, 0x42c148 + (uint32_t)(bas * 4));
        sub_402240(bekle);
    } while (degisti != 0);
}

/* 0x402a50: [bas,son] palet girdilerini bir yukarı kaydırır; bas'a (kip 1) son'un rengi, yoksa siyah */
void sub_402a50(int32_t bas, int32_t son, int32_t kip)
{
    uint8_t r, g, b;
    int32_t k;
    if (D32(0x434998) == 1) return;
    if (kip == 1) {
        g = D8(0x42c149 + son * 4);
        b = D8(0x42c14a + son * 4);
        r = D8(0x42c148 + son * 4);
    } else {
        r = 0; g = 0; b = 0;
    }
    if (son > bas) {
        for (k = son; k > bas; k--)
            D32(0x42c148 + k * 4) = D32(0x42c148 + (k - 1) * 4);
    }
    D8(0x42c148 + bas * 4) = r;
    D8(0x42c149 + bas * 4) = g;
    D8(0x42c14a + bas * 4) = b;
    p1_palet_yaz(bas, son - bas + 1, 0x42c148 + (uint32_t)(bas * 4));
}

/* 0x402af0: [bas,son] palet girdilerini bir aşağı kaydırır; son'a (kip 1) bas'ın rengi, yoksa siyah */
void sub_402af0(int32_t bas, int32_t son, int32_t kip)
{
    uint8_t r, g, b;
    int32_t k;
    if (D32(0x434998) == 1) return;
    if (kip == 1) {
        g = D8(0x42c149 + bas * 4);
        b = D8(0x42c14a + bas * 4);
        r = D8(0x42c148 + bas * 4);
    } else {
        r = 0; g = 0; b = 0;
    }
    if (bas < son) {
        for (k = bas; k < son; k++)
            D32(0x42c148 + k * 4) = D32(0x42c148 + (k + 1) * 4);
    }
    D8(0x42c148 + son * 4) = r;
    D8(0x42c149 + son * 4) = g;
    D8(0x42c14a + son * 4) = b;
    p1_palet_yaz(bas, son - bas + 1, 0x42c148 + (uint32_t)(bas * 4));
}

/* 0x402ba0: say dword'lük (r,g,b üçlüleri) diziyi 3 öğe sola döndürür, ilk üçlüyü palet girdisine yazar */
void sub_402ba0(int32_t dizin, int32_t say, int32_t *dizi)
{
    int32_t a0, a1, a2, k;
    if (D32(0x434998) == 1) return;
    a0 = dizi[0];
    a1 = dizi[1];
    a2 = dizi[2];
    for (k = 0; k <= say - 4; k++)
        dizi[k] = dizi[k + 3];
    dizi[say - 3] = a0;
    dizi[say - 2] = a1;
    dizi[say - 1] = a2;
    sub_402c10(dizin, dizi[0], dizi[1], dizi[2]);
}

/* 0x402c10: tek palet girdisini ayarlar */
void sub_402c10(int32_t dizin, int32_t r, int32_t g, int32_t b)
{
    if (D32(0x434998) == 1) return;
    D8(0x42c148 + dizin * 4) = (uint8_t)r;
    D8(0x42c149 + dizin * 4) = (uint8_t)g;
    D8(0x42c14a + dizin * 4) = (uint8_t)b;
    p1_palet_yaz(dizin, 1, 0x42c148 + (uint32_t)(dizin * 4));
}

/* 0x402c60: ses tamponlarını sıfırlayıp DirectSound'u kurar */
void sub_402c60(void *hwnd)
{
    sub_402f90();
    sub_402c80(hwnd);
}
