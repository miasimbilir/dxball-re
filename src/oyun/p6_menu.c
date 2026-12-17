#include "oyun.h"
#include "surum.h"
#include "ek_giris_bayrak.h"

/*
 * p6: yüksek skor ekranı ve score.dat, giriş/jenerik ekranı, ana menü ekranı,
 * oyun durumu (0x431fd0) makinesi ve kare işlevi. Adres aralığı 0x409410-0x40b2d0.
 */

/* 0x40d770 (başka parça) x87 yığınında double döndürür; örtük bildirim int sanar.
 * Sahibi parçanın başlığı yoksa (tek dosya derlemesi) burada bildir. */
#if !__has_include("p7_sistem.h")
double sub_40d770(int32_t aci);
#endif

#define P6_SURF(a) ((DDSurf *)PSLOT(a))

/* IDirectDrawSurface::Blt(dst, drect, src, srect, DDBLT_WAIT, NULL).
 * Clipper bağlı birincil yüzeyde kırpmalı kopya. */
void p6_blt(DDSurf *dst, DDRect *drect, DDSurf *src, DDRect *srect)
{
    if (dst == P6_SURF(0x4349ac) && PSLOT(0x4349bc) != NULL)
        dds_blt_clipped(dst, drect, src, srect, 0x1000000);
    else
        dds_blt(dst, drect, src, srect, 0x1000000, 0);
}

/* IDirectDraw::WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN): 60 Hz tarama varsayılır,
 * bir sonraki 1/60 s sınırına kadar bekler. */
void p6_vblank_bekle(void)
{
    uint64_t f = plat_perf_freq();
    uint64_t t = plat_perf_counter();
    uint64_t hedef;
    if (f == 0) { plat_sleep_ms(17); return; }
    hedef = ((t * 60u) / f + 1u) * f / 60u;
    for (;;) {
        uint64_t simdi = plat_perf_counter();
        if (simdi >= hedef) break;
        if ((hedef - simdi) * 1000u / f > 1u) plat_sleep_ms(1);
    }
}

/* ------------------------------------------------------------------------- */

/* 0x409410: yüksek skor ekranı durumuna giriş (highscor.pcx, fontlar, müzik) */
void sub_409410(void)
{
    sub_401000();
    sub_402710(P6_SURF(0x431fcc), 0);
    sub_402490(P6_SURF(0x431fcc), (char *)DPTR(0x416670), 2, 0, 0);    /* "highscor.pcx" */
    sub_40c080(0, 1, (char *)DPTR(0x4163a4));                          /* "mainmenu.sbk" */
    sub_40c080(1, 0, (char *)DPTR(0x416664));                          /* "sysfont.sbk" */
    sub_40bd70(0);
    sub_40bd80(1);
    sub_402100((char *)DPTR(0x416644), 1);                             /* "acker-gs.mds" */
    sub_401630(P6_SURF(0x4349b4));
    if (D32(0x417a04) == 0)
        sub_401640(P6_SURF(0x4349b0));
    else
        sub_401640(P6_SURF(0x4349ac));
    sub_409a30();
    D8(0x431f60) = 0;
    D32(0x431f88) = 0;
    D32(0x431f94) = 0;
    D32(0x431f8c) = 0;
    D32(0x431f9c) = -1;
    /* skor >= listedeki en düşük skor (işaretsiz) ise isim girişi */
    D32(0x431f90) = (DU32(0x431cbc) < DU32(0x431f58)) ? 0 : 1;
    D32(0x431f98) = 0;
    sub_40aad0();
    sub_402770(1, 6, 0, 0xff, 1);
}

/* 0x409510: yüksek skor ekranının karesini çizer (arka plan + başlık/skor) */
void sub_409510(void)
{
    DDRect r;
    char buf[100];

    r.left = 0; r.top = 0; r.right = 0x280; r.bottom = 0x1e0;
    sub_402710(P6_SURF(0x4349ac), 0);
    if (D32(0x417a04) == 0)
        sub_402710(P6_SURF(0x4349b0), 0);
    sub_402710(P6_SURF(0x4349b4), 0);
    p6_blt(P6_SURF(0x4349b4), &r, P6_SURF(0x431fcc), &r);
    sub_40bd60(P6_SURF(0x4349b4));
    if (D32(0x431f98) == 1) {
        sub_409900();
    } else if (D32(0x431f90) == 1) {
        sub_40c720(0x140, 0xaa, metin_uz(0x4166a0, 0x16), metin(0x4166a0));   /* "You have a high score!" */
        sub_40c6b0(0x46, 0xc8, metin_uz(0x41668c, 0x10), metin(0x41668c));    /* "Enter your name:" */
    } else {
        sub_40c720(0x140, 0xaa, metin_uz(0x416680, 0xb), metin(0x416680));    /* "Your score:" */
        crt_ultoa(DU32(0x431cbc), buf, 10);
        sub_40c720(0x140, 0xc8, (int32_t)strlen(buf), buf);
    }
    p6_blt(P6_SURF(0x4349ac), &r, P6_SURF(0x4349b4), &r);
    if (D32(0x417a04) == 0)
        p6_blt(P6_SURF(0x4349b0), &r, P6_SURF(0x4349b4), &r);
}

/* 0x4096a0: yüksek skor durumunun kare işleyicisi (isim girişi, imleç, tık) */
void sub_4096a0(void)
{
    int32_t x, y, t;

    if (D32(0x417a04) != 0)
        sub_402240(1);
    sub_401430();
    x = D32(0x434970);
    y = D32(0x434978);
    D32(0x431fd8) = x;
    D32(0x431fdc) = y;
    if (x > 0x257) { x = 0x257; D32(0x431fd8) = x; }
    if (x < 8) D32(0x431fd8) = 8;
    if (y > 0x1bf) D32(0x431fdc) = 0x1bf;

    if (D32(0x431f90) == 1) {
        if (D32(0x417a04) == 0)
            sub_40bd60(P6_SURF(0x4349b0));
        else
            sub_40bd60(P6_SURF(0x4349ac));
        sub_40c6b0(0x46, 0xe6, (int32_t)strlen((char *)DPTR(0x431f60)), (char *)DPTR(0x431f60));
        if (D32(0x431f8c) == 1) {
            int32_t w = sub_40c760((int32_t)strlen((char *)DPTR(0x431f60)), (char *)DPTR(0x431f60));
            sub_40c6b0(w + 0x47, 0xe6, metin_uz(0x4166b8, 1), metin(0x4166b8));   /* "_" imleci */
        }
        if (sub_40db80(D32(0x431f94), 0x12c) != 0) {
            D32(0x431f8c) = 1 - D32(0x431f8c);
            D32(0x431f94) = (int32_t)sub_40db20();
        }
        sub_401200(0, 0xd2, 0x27f, 0xea);   /* RECT değerle: {0, 0xd2, 0x27f, 0xea} */
    }
    if (D32(0x417a04) == 0)
        sub_401650();
    if (D32(0x431f98) == 1 && D32(0x431f90) == 0) {
        if (sub_40db80(D32(0x431f94), 100) != 0) {
            D32(0x431f94) = (int32_t)sub_40db20();
            sub_402af0(0xc8, 0xcf, 1);
        }
    }
    t = D32(0x434990);
    if (t == 1) {
        if (D32(0x431f90) != 0) {
            sub_402240(1);
        } else if (D32(0x431f98) == 0) {
            sub_402770(1, 6, 0, 0xff, 0);
            D32(0x431f98) = 1;
            sub_402490(P6_SURF(0x431fcc), (char *)DPTR(0x416670), 2, 0, 0);   /* "highscor.pcx" */
            sub_40aad0();
            sub_402770(1, 6, 0, 0xff, 1);
        } else {
            D32(0x431fc8) = 1;
            D32(0x431fc4) = 0;
        }
        t = 0;
        D32(0x434990) = 0;
    }
    if (t == 2)
        D32(0x434990) = 0;
}

/* 0x4098e0: yüksek skor durumunda tuş: isim girişi açıksa 409f80'e ilet */
void sub_4098e0(int32_t c)
{
    if (D32(0x431f90) == 1)
        sub_409f80(c);
}

/* 0x409900: yüksek skor listesini çizer (15 satır; yeni girilen satır çerçeveli) */
void sub_409900(void)
{
    int32_t i = 0;
    int32_t y = 0xaa;
    uint32_t e = 0x431cc8;
    char buf[20];

    do {
        if (i == D32(0x431f9c)) {
            int32_t y1 = y - 0xe;
            int32_t y2 = y + 4;
            sub_40d850(P6_SURF(0x434960), 5, y1, 0x27b, y1, 0xc8);
            sub_40d850(P6_SURF(0x434960), 5, y2 + 1, 0x27b, y2 + 1, 0xc8);
            sub_40d850(P6_SURF(0x434960), 5, y1, 5, y2, 0xc8);
            sub_40d850(P6_SURF(0x434960), 0x27b, y1, 0x27b, y2, 0xc8);
        }
        sub_40c6b0(0xa, y, (int32_t)strlen((char *)DPTR(e)), (char *)DPTR(e));
        crt_ultoa(DU32(e + 0x28), buf, 10);
        {
            int32_t n = (int32_t)strlen(buf);
            int32_t w = sub_40c760(n, buf);
            sub_40c6b0(0x276 - w, y, n, buf);
        }
        y += 0x14;
        e += 0x2c;
        i++;
    } while (e <= 0x431f30);
}

/* 0x409a30: score.dat'ı okur (15 x 0x2c bayt -> 0x431cc8) */
void sub_409a30(void)
{
    PSLOT(0x434964) = crt_fopen((const char *)DPTR(0x4166bc) /* "score.dat" */, (const char *)DPTR(0x416060)); /* "rb" */
    if (PSLOT(0x434964) != NULL) {
        fread(DPTR(0x431cc8), 0x2c, 0xf, (FILE *)PSLOT(0x434964));
        fclose((FILE *)PSLOT(0x434964));
    }
}

/* 0x409a70: yeni skoru listeye yerleştirir ve score.dat'a yazar; sıra (0-14) ya da -1 */
int32_t sub_409a70(char *ad, uint32_t skor)
{
    int32_t k;
    uint32_t p;

    sub_409a30();
    if (skor < DU32(0x431f58))
        return -1;

    k = 0xe;
    p = 0x431f58;
    do {
        if (DU32(p) > skor) break;
        p -= 0x2c;
        k--;
    } while ((int32_t)p >= 0x431cf0);
    k++;

    if (k != 0xe && k <= 0xd) {
        /* alttaki girdileri bir aşağı kaydır */
        int32_t n = 0xe - k;
        uint32_t d = 0x431f30;
        do {
            strcpy((char *)DPTR(d), (char *)DPTR(d - 0x2c));
            d -= 0x2c;
            D32(d + 0x54) = D32(d + 0x28);
            n--;
        } while (n != 0);
    }
    strcpy((char *)DPTR(0x431cc8 + k * 0x2c), ad);
    DU32(0x431cf0 + k * 0x2c) = skor;

    if (crt_access((const char *)DPTR(0x4166bc) /* "score.dat" */, 2) == 0) {
        PSLOT(0x434964) = crt_fopen((const char *)DPTR(0x4166bc), (const char *)DPTR(0x41648c));   /* "wb" */
        if (PSLOT(0x434964) != NULL) {
            fwrite(DPTR(0x431cc8), 0x2c, 0xf, (FILE *)PSLOT(0x434964));
            fclose((FILE *)PSLOT(0x434964));
        }
    }
    return k;
}

/* 0x409bb0: varsayılan yüksek skor listesi (kayan metin satırları); score.dat yoksa yazar */
void sub_409bb0(void)
{
    static const uint32_t metin[15] = {
        0x416884, 0x41685c, 0x41683c, 0x416814, 0x4167ec, 0x4167c4, 0x41679c, 0x41677c,
        0x416758, 0x41673c, 0x416714, 0x4166ec, 0x4166c8, 0x416714, 0x416714
    };
    int i;

    for (i = 0; i < 15; i++) {
        D8(0x431cc8 + i * 0x2c) = 0;
        strcat((char *)DPTR(0x431cc8 + i * 0x2c), (const char *)DPTR(metin[i]));
        D32(0x431cf0 + i * 0x2c) = 0x96 - i * 10;
    }
    if (crt_access((const char *)DPTR(0x4166bc) /* "score.dat" */, 0) == -1) {
        PSLOT(0x434964) = crt_fopen((const char *)DPTR(0x4166bc), (const char *)DPTR(0x41648c));   /* "wb" */
        if (PSLOT(0x434964) != NULL) {
            fwrite(DPTR(0x431cc8), 0x2c, 0xf, (FILE *)PSLOT(0x434964));
            fclose((FILE *)PSLOT(0x434964));
        }
    }
}

/* 0x409f80: isim girişine bir tuş (Enter kaydeder, Backspace siler, boşluk/rakam/harf ekler) */
void sub_409f80(int32_t c)
{
    int8_t ch = (int8_t)c;
    int32_t n;

    if (ch == 0xd) {
        D32(0x431f9c) = sub_409a70((char *)DPTR(0x431f60), DU32(0x431cbc));
        D32(0x431f90) = 0;
        sub_402770(1, 6, 0, 0xff, 0);
        D32(0x431f98) = 1;
        sub_402490(P6_SURF(0x431fcc), (char *)DPTR(0x416670), 2, 0, 0);   /* "highscor.pcx" */
        sub_40aad0();
        sub_402770(1, 6, 0, 0xff, 1);
    }
    n = D32(0x431f88);
    if (ch == 8 && n > 0) {
        n--;
        D32(0x431f88) = n;
        D8(0x431f60 + n) = 0;
    }
    if (ch == 0x20 || (ch >= 0x30 && ch <= 0x39)) {
        if (n >= 0x1e) {
            sub_402240(1);
        } else {
            D8(0x431f60 + n) = (uint8_t)ch;
            D8(0x431f61 + n) = 0;
            n++;
            D32(0x431f88) = n;
        }
    }
    /* Türkçe kip: ç ğ ı ö ş ü tuşları ve Türkçe Q'da i/İ (cp1254 kodlarıyla) */
    if (ceviri_acik()) {
        static const uint8_t kucuk[] = { 0xE7, 0xF0, 0xFD, 0xF6, 0xFE, 0xFC };   /* ç ğ ı ö ş ü */
        static const uint8_t buyuk[] = { 0xC7, 0xD0, 'I',  0xD6, 0xDE, 0xDC };   /* Ç Ğ I Ö Ş Ü */
        int buyuk_mu = D32(0x434988) == 1, r = 0;
        int k = c & 0xff;   /* özgün ch işaretli bayt; Türkçe kodlar 0x80 üstü */
        if (k >= VK_TR_C && k <= VK_TR_U) r = buyuk_mu ? buyuk[k - VK_TR_C] : kucuk[k - VK_TR_C];
        else if (k == 'I' && plat_klavye_turkce_q()) r = buyuk_mu ? 0xDD : 'i';   /* İ / i */
        if (r) {
            n = D32(0x431f88);
            if (n >= 0x1e) { sub_402240(1); return; }
            D8(0x431f60 + n) = (uint8_t)r;
            D8(0x431f61 + n) = 0;
            D32(0x431f88) = n + 1;
            return;
        }
    }
    if (ch >= 0x41 && ch <= 0x5a) {
        int r = tolower((int)ch);
        if (D32(0x434988) == 1)
            r = toupper((int)(int8_t)r);
        n = D32(0x431f88);
        if (n >= 0x1e) {
            sub_402240(1);
            return;
        }
        D8(0x431f60 + n) = (uint8_t)r;
        D8(0x431f61 + n) = 0;
        n++;
        D32(0x431f88) = n;
    }
}

/* 0x40a0b0: giriş/jenerik ekranı durumuna giriş (intro.pcx, candy/chisel2 fontu, kayan yazı) */
void sub_40a0b0(void)
{
    int32_t n, i;

    sub_401000();
    sub_402710(P6_SURF(0x431fcc), 0);
    sub_402490(P6_SURF(0x431fcc), (char *)DPTR(0x417784), 2, 0, 0);    /* "intro.pcx" */
    sub_40c080(0, 0, (char *)DPTR(0x417778));                          /* "candy.sbk" */
    sub_40c080(1, 0, (char *)DPTR(0x41776c));                          /* "chisel2.sbk" */
    sub_40bd70(0);
    sub_40bd80(1);
    sub_403000(0, (char *)DPTR(0x417760));                             /* "whine.wav" */
    sub_401630(P6_SURF(0x4349b4));
    if (D32(0x417a04) == 0)
        sub_401640(P6_SURF(0x4349b0));
    else
        sub_401640(P6_SURF(0x4349ac));
    D32(0x431fa8) = 0;
    D32(0x431fb0) = 0;
    D32(0x431fa4) = (int32_t)strlen(metin(0x4168b0));           /* kayan yazı uzunluğu */
    D32(0x431fb8) = 0;
    D32(0x431fb4) = 0;
    D32(0x431fa0) = 0;
    D32(0x431fbc) = 0;
    D32(0x431fac) = 0;
    /* SetColorKey(DDCKEY_SRCBLT, {0, 0}) */
    dds_set_colorkey(P6_SURF(0x4349b4), 0);
    sub_40aad0();
    sub_4032b0(0, 0, 0, 0);
    n = D32(0x417758);
    if (n + 0x30 >= 0x30) {
        for (i = 0; i < n + 1; i++) {
            D8(0x42c608 + i * 4) = 0;
            D8(0x42c609 + i * 4) = 0;
            D8(0x42c60a + i * 4) = 0;
        }
    }
    sub_402770(1, 6, 0, 0xff, 1);
}

/* 0x40a200: giriş ekranının sabit kısmını çizer (çizgili şerit, ekran kartı bilgisi, yazar) */
void sub_40a200(void)
{
    DDRect r1, r2;
    int32_t y;

    r1.left = 0; r1.top = 0; r1.right = 0x280; r1.bottom = 0x1e0;
    sub_402710(P6_SURF(0x4349ac), 0);
    if (D32(0x417a04) == 0)
        sub_40d990(P6_SURF(0x4349b0), 0, 0, 0x27f, 0x1df, 0);
    sub_402710(P6_SURF(0x4349b4), 0);
    p6_blt(P6_SURF(0x4349b4), &r1, P6_SURF(0x431fcc), &r1);
    r2.left = 0; r2.top = 0x13; r2.right = 0x27f; r2.bottom = 0xa9;
    p6_blt(P6_SURF(0x4349ac), &r2, P6_SURF(0x4349b4), &r2);
    if (D32(0x417a04) == 0) {
        sub_401640(P6_SURF(0x4349ac));
        sub_40a850();
        sub_401640(P6_SURF(0x4349b0));
    }
    for (y = 0x9b; y <= D32(0x417758) * 2 + 0x9b; y += 2) {
        int32_t v = (y - 0x9b) / 2;
        int32_t c = (int32_t)(((uint32_t)v & 0xffffff00u) | (uint8_t)(v + 0x30));
        sub_40d850(P6_SURF(0x4349ac), 0, y, 0x27f, y, c);
        sub_40d850(P6_SURF(0x4349ac), 0, y + 1, 0x27f, y + 1, c);
    }
    sub_40bd60(P6_SURF(0x4349ac));
    sub_40bd80(0);
    {
        /* Sadeleştirilmiş emeği geçenler (kullanıcı kararı 16.12.2026, iki dilde de): 1996'nın
         * "VIDEO CARD" durum satırları (recomp'ta anlamsız), e-posta ve kapanmış web adresi
         * (0x4178d4.., 0x417800, 0x4177e8, 0x4177bc, 0x417790) gösterilmez. Satırlar ortalanır;
         * en alta Türkçede çevirmen, orijinal dilde recomp satırı girer. */
        const char *cv = ek_metin("cevirmen_etiket"), *ca = ek_metin("cevirmen_ad");
        /* değer sütunu: Türkçe etiket "RECOMP/ÇEVİRİ:" uzun olduğu için sağa kayar */
        int32_t x = (cv && ca) ? 0xe6 : 0xb4;
        if (!cv || !ca) { cv = "RECOMP:"; ca = "MIASIMBILIR"; }   /* orijinal dilde recomp imzası (kullanıcı isteği) */
        if (x == 0xe6) {   /* Fransızca "RECOMP/TRADUCTION :" gibi daha uzun etiketler: sütun etiketlerin ardına */
            int32_t w = sub_40c760((int32_t)strlen(cv), cv);
            int32_t w1 = sub_40c760(metin_uz(0x417834, 7), metin(0x417834)), w2 = sub_40c760(metin_uz(0x417818, 7), metin(0x417818));
            if (w1 > w) w = w1;
            if (w2 > w) w = w2;
            if (0x14 + w + 12 > x) x = 0x14 + w + 12;
        }
        int32_t y = 0x100;
        giris_bayrak_temizle();
        sub_40c6b0(0x14, y, metin_uz(0x417834, 7), metin(0x417834));                       /* "AUTHOR:" */
        sub_40c6b0(x, y, metin_uz(0x417820, 0x10), metin(0x417820));
        giris_bayrak_ekle(BAYRAK_ABD, x + sub_40c760(metin_uz(0x417820, 0x10), metin(0x417820)), y);
        y += 0x14;
        sub_40c6b0(0x14, y, metin_uz(0x417818, 7), metin(0x417818));                       /* "3D GFX:" */
        sub_40c6b0(x, y, metin_uz(0x417808, 0xe), metin(0x417808));
        giris_bayrak_ekle(BAYRAK_KANADA, x + sub_40c760(metin_uz(0x417808, 0xe), metin(0x417808)), y);
        y += 0x14;                                        /* en altta: Türkçede çevirmen, orijinalde recomp */
        sub_40c6b0(0x14, y, (int32_t)strlen(cv), cv);
        sub_40c6b0(x, y, (int32_t)strlen(ca), ca);
        giris_bayrak_ekle(BAYRAK_TURK, x + sub_40c760((int32_t)strlen(ca), ca), y);
    }
    if (D32(0x417a04) == 0)
        p6_blt(P6_SURF(0x4349b0), &r1, P6_SURF(0x4349ac), &r1);
}

/* 0x40a510: giriş ekranının kare işleyicisi (kayan yazı, dalgalı şerit, palet döngüsü) */
void sub_40a510(void)
{
    int32_t x, y, t;

    sub_4032b0(0, 0, 0, 0);
    if (D32(0x417a04) != 0)
        sub_402240(1);
    sub_401430();
    x = D32(0x434970);
    y = D32(0x434978);
    D32(0x431fd8) = x;
    D32(0x431fdc) = y;
    if (x > 0x257) { x = 0x257; D32(0x431fd8) = x; }
    if (x < 8) D32(0x431fd8) = 8;
    if (y > 0x1bf) D32(0x431fdc) = 0x1bf;
    sub_40a780();
    sub_40a6c0();
    if (D32(0x417a04) == 0)
        sub_401650();
    sub_402ba0(0xbd, 0x42, (int32_t *)DPTR(0x417650));
    sub_40a970();
    t = D32(0x434990);
    if (t == 1) {
        D32(0x431fc8) = t;
        D32(0x431fc4) = 0;
        t = 0;
        D32(0x434990) = 0;
    }
    if (t == 2)
        D32(0x434990) = 0;
}

/* 0x40a5f0: giriş ekranında tuş: ana menüye dön (değişken kullanılmıyor) */
void sub_40a5f0(int32_t c)
{
    (void)c;
    D32(0x431fc8) = 1;
    D32(0x431fc4) = 0;
}

/* 0x40a610: giriş ekranından çıkış (ses durdur; a != 0 ise karart, temizle, kaynakları bırak) */
void sub_40a610(int32_t a)
{
    DDRect r;

    r.left = 0; r.top = 0; r.right = 0x280; r.bottom = 0x1e0;
    sub_403370(0);
    if (a != 0) {
        sub_402770(1, 6, 0, 0xff, 0);
        sub_402710(P6_SURF(0x4349b4), 0);
        sub_402710(P6_SURF(0x4349ac), 0);
        if (D32(0x417a04) == 0)
            p6_blt(P6_SURF(0x4349b0), &r, P6_SURF(0x4349b4), &r);
        sub_40bcc0();
        sub_402f90();
        sub_402200();
    }
}

/* 0x40a6c0: kayan yazı şeridini sinüs dalgasıyla 5 piksellik sütunlar halinde çizer */
void sub_40a6c0(void)
{
    DDRect r;
    int32_t x = 0x28;
    DDSurf *dst;
    int32_t k;

    r.top = 0x1b8;
    r.bottom = 0x1db;
    do {
        r.left = x;
        r.right = x + 5;
        if (D32(0x4349c8) != 0)
            dst = P6_SURF(0x4349ac);
        else
            dst = P6_SURF(0x41c728);
        k = crt_ftol(sub_40d770(x) * DF64(0x415240));   /* -20.0 */
        dds_bltfast(dst, x, 0x1a4 - k, P6_SURF(0x4349b4), &r, 0x10);
        x += 5;
    } while (x <= 0x253);
}

/* 0x40a780: kayan yazıyı 4 piksel sola kaydırır, gerektiğinde sıradaki harfi basar */
void sub_40a780(void)
{
    DDRect r;
    int32_t w;

    sub_40bd80(1);
    D32(0x431fb8) = D32(0x431fb8) + 4;
    if (D32(0x431fb8) > D32(0x431fb4)) {
        D32(0x431fb0) = D32(0x431fb0) + 1;
        if (D32(0x431fb0) > D32(0x431fa4) - 1)
            D32(0x431fb0) = 0;
        sub_40bd60(P6_SURF(0x4349b4));
        w = sub_40c5a0((int32_t)(uint8_t)metin(0x4168b0)[D32(0x431fb0)], 0x258, 0x1d6);
        w = w + 1;
        D32(0x431fb4) = w;
        if (w == 1)
            D32(0x431fb4) = 0xf;
        D32(0x431fb8) = 0;
    }
    r.left = 0x28; r.top = 0x1b8; r.right = 0x27f; r.bottom = 0x1db;
    dds_bltfast(P6_SURF(0x4349b4), 0x24, 0x1b8, P6_SURF(0x4349b4), &r, 0x10);
}

/* 0x40a850: giriş ekranında iki yatay şeridi sinüsle aşağı-yukarı oynatır */
void sub_40a850(void)
{
    DDRect r1, r2;
    int32_t a;
    DDSurf *dst;

    r1.left = 0; r1.top = 0x14f; r1.right = 0x27f; r1.bottom = 0x161;
    r2.left = 0; r2.top = 0x16a; r2.right = 0x27f; r2.bottom = 0x17c;
    a = D32(0x431fac) + 0x14;
    D32(0x431fac) = a;
    if (a > 0x167) {
        a = a % 0x168;
        D32(0x431fac) = a;
    }
    D32(0x431fa0) = crt_ftol(sub_40d770(a) * DF64(0x415248));            /* 3.0 */
    D32(0x431fbc) = crt_ftol(sub_40d770(-D32(0x431fac)) * DF64(0x415248));
    if (D32(0x4349c8) != 0)
        dst = P6_SURF(0x4349ac);
    else
        dst = P6_SURF(0x41c728);
    dds_bltfast(dst, 0, D32(0x431fa0) + 3, P6_SURF(0x4349b4), &r1, 0x10);
    dds_bltfast(dst, 0, D32(0x431fbc) + 0x7f, P6_SURF(0x4349b4), &r2, 0x10);
}

/* 0x40a970: giriş ekranı palet efekti (0x30.. renklerini söndürür, sinüsle iki parlak çizgi) */
void sub_40a970(void)
{
    int32_t n, i, h, m, k;
    uint8_t v;

    if (D32(0x434998) != 0)
        return;
    n = D32(0x417758);
    if (n + 0x30 >= 0x30) {
        for (i = 0; i < n + 1; i++) {
            v = D8(0x42c208 + i * 4);
            if (v != 0) D8(0x42c208 + i * 4) = (uint8_t)(v - 4);
            v = D8(0x42c20a + i * 4);
            if (v != 0) D8(0x42c20a + i * 4) = (uint8_t)(v - 2);
        }
    }
    h = n / 2;
    m = h + 0x30;
    k = crt_ftol(sub_40d770(D32(0x41775c)) * (double)(h - 1));
    D32(0x431fc0) = k;
    D32(0x41775c) = D32(0x41775c) + 1;
    if (D32(0x41775c) > 0x167)
        D32(0x41775c) = D32(0x41775c) % 0x168;
    D8(0x42c148 + (m + k) * 4) = 0xa0;
    D8(0x42c14c + (m + k) * 4) = 0xa0;
    D8(0x42c14a + (m - k) * 4) = 0xa0;
    D8(0x42c14e + (m - k) * 4) = 0xa0;
    /* SetEntries(0, 0x30, n + 0x30, 0x42c208): sayı özgünde de n + 0x30 */
    plat_set_palette(0x30, D32(0x417758) + 0x30, DPTR(0x42c208));
}

/* 0x40aa50: her kare yüzey kaybı denetimi (kayıpsa geri yükle ve yeniden çiz) */
void sub_40aa50(void)
{
    int32_t hr;

    if (D32(0x434998) != 0) {
        if (D32(0x4349a4) == 1) {
            sub_40aaa0();
            D32(0x4349a4) = 0;
        }
        return;
    }
    hr = DD_OK;   /* birincil->GetBltStatus(DDGBS_CANBLT): platformda yüzey kaybolmaz */
    if ((uint32_t)hr == 0x887601c2u)
        sub_40aaa0();
    if (D32(0x4349a4) == 1)
        D32(0x4349a4) = 0;
}

/* 0x40aaa0: yüzeyleri geri yükler (Restore), resimleri yeniden yükler, ekranı yeniden çizer */
void sub_40aaa0(void)
{
    /* birincil->Restore() ve 0x4349b4->Restore(): DD_OK */
    sub_40bd00();
    sub_40aad0();
}

/* 0x40aad0: geçerli durumun ekranını çizer (0x431fd0'a göre) */
void sub_40aad0(void)
{
    switch (DU32(0x431fd0)) {
    case 0: sub_40af80(); break;
    case 1: sub_4043d0(); break;
    case 2: sub_403660(); break;
    case 3: sub_409510(); break;
    case 4: sub_40a200(); break;
    default: break;
    }
}

/* 0x40ab10: kare işlevi (ilk karede kurulum, yüzey/ses tamponu denetimi, durum işleyicisi, durum geçişi) */
void sub_40ab10(void)
{
    if (D32(0x417a00) != 0) {
        sub_40ad10();
        sub_40ac60();
        D32(0x417a00) = 0;
        D32(0x4349a4) = 0;
    }
    sub_40aa50();
    if (PSLOT(0x42ca10) != NULL) {
        /* birincil ses tamponu (0x42ca14)->GetStatus: platformda tampon kaybolmaz */
        uint32_t st = 0;
        if (st & 2) {
            /* ->Restore(): hiçbir şey */
        }
    }
    switch (DU32(0x431fd0)) {
    case 0: sub_40b1f0(); break;
    case 1: sub_4044d0(); break;
    case 2: sub_403750(); break;
    case 3: sub_4096a0(); break;
    case 4: sub_40a510(); break;
    default: break;
    }
    /* geçiş istendiyse (0x431fc8) bayraklar hemen kalkar: geçişin kararma/aydınlanma döngüleri
     * bu işleve dönmeden ekranı çizer, kaplama orada güncellenemez */
    giris_bayrak_kare(DU32(0x431fd0) == 4 && D32(0x431fc8) == 0);
    if (D32(0x431fc8) != 0) {
        sub_40aca0(1);
        D32(0x431fd0) = D32(0x431fc4);
        sub_40ac60();
        D32(0x431fc8) = 0;
    }
    /* özgün eax = 1 döndürür; çağıran kullanmıyor */
}

/* 0x40abf0: WM_KEYDOWN tuşunu (vk) geçerli durumun tuş işleyicisine iletir */
void sub_40abf0(int32_t vk)
{
    switch (DU32(0x431fd0)) {
    case 0: sub_40b2a0(vk); break;
    case 1: sub_404ad0(vk); break;
    case 2: sub_403a00(vk); break;
    case 3: sub_4098e0(vk); break;
    case 4: sub_40a5f0(vk); break;
    default: break;
    }
}

/* 0x40ac60: geçerli duruma giriş (yükleme) işlevi */
void sub_40ac60(void)
{
    switch (DU32(0x431fd0)) {
    case 0: sub_40ae80(); break;
    case 1: sub_404120(); break;
    case 2: sub_403570(); break;
    case 3: sub_409410(); break;
    case 4: sub_40a0b0(); break;
    default: break;
    }
}

/* 0x40aca0: geçerli durumdan çıkış (Esc ve durum geçişi) */
void sub_40aca0(int32_t a)
{
    switch (DU32(0x431fd0)) {
    case 0: sub_40bbf0(a); break;
    case 1: sub_408f70(a); break;
    case 2: sub_403f30(a); break;
    case 3: sub_40bbf0(a); break;
    case 4: sub_40a610(a); break;
    default: break;
    }
}

/* 0x40ad10: ilk kurulum: 640x480 resim yüzeyi, skorlar, default.bds, tohum, yenileme hızı ölçümü */
void sub_40ad10(void)
{
    int32_t hr;
    uint32_t t0, t1;
    int32_t i;
    int32_t c0;

    /* IDirectDraw::CreateSurface(CAPS|HEIGHT|WIDTH, 480x640, OFFSCREENPLAIN|SYSTEMMEMORY) */
    PSLOT(0x431fcc) = dds_create(0x280, 0x1e0);
    hr = (PSLOT(0x431fcc) != NULL) ? DD_OK : 1;
    if (hr != DD_OK) {
        exit(1);
        return;
    }
    D32(0x431fc8) = 0;
    D32(0x431fd0) = 4;
    D32(0x431fc4) = 4;
    sub_409bb0();
    sub_409a30();
    sub_403d50((char *)DPTR(0x4163dc));                                /* "default.bds" */
    sub_40ae30();
    sub_402710(P6_SURF(0x4349ac), 0);
    sub_4022b0();
    t0 = (uint32_t)sub_40db20();
    for (i = 0x20; i != 0; i--)
        p6_vblank_bekle();                                             /* WaitForVerticalBlank(1, 0) */
    t1 = (uint32_t)sub_40db20();
    c0 = ((uint32_t)(t1 - t0) > 0x190u) ? 1 : 0;   /* 32 tarama 400 ms'den uzunsa */
    D32(0x4349c0) = c0;
    if (D32(0x4349c8) == 1) {
        c0 = 0;
        D32(0x4349c0) = 0;
    }
    if (D32(0x417a08) == 0 && c0 == 0)
        D32(0x4349c8) = 1;
    D32(0x4349c4) = (int32_t)sub_40db20();
}

/* 0x40ae20: rand() % n (işaretli) */
int32_t sub_40ae20(int32_t n)
{
    return crt_rand() % n;
}

/* 0x40ae30: rastgele tohumu timeGetTime() % 300 ile atar */
void sub_40ae30(void)
{
    crt_srand(plat_ticks_ms() % 0x12cu);
}

/* 0x40ae50: kapanış: geçerli durumdan çık, resim yüzeyini bırak */
void sub_40ae50(int32_t a)
{
    if (D32(0x417a00) != 0)
        sub_40aca0(a);
    if (PSLOT(0x431fcc) != NULL) {
        dds_free(P6_SURF(0x431fcc));
        PSLOT(0x431fcc) = NULL;
    }
}

/* 0x40ae80: ana menü durumuna giriş (mainmenu.pcx, fontlar, ethno_pa.mds) */
void sub_40ae80(void)
{
    sub_401000();
    sub_402710(P6_SURF(0x431fcc), 0);
    sub_402490(P6_SURF(0x431fcc), (char *)DPTR(0x4178e0), 2, 0, 0);    /* "mainmenu.pcx" */
    sub_40c080(0, 1, (char *)DPTR(0x4163a4));                          /* "mainmenu.sbk" */
    sub_40c080(1, 0, (char *)DPTR(0x4165f8));                          /* "thefont.sbk" */
    sub_40c080(2, 0, (char *)DPTR(0x4163b4));                          /* "sfont.sbk" */
    sub_40bd70(0);
    sub_40bd80(1);
    sub_402100((char *)DPTR(0x416628), 1);                             /* "ethno_pa.mds" */
    sub_401630(P6_SURF(0x4349b4));
    D32(0x4331d0) = 0;
    if (D32(0x417a04) == 0)
        sub_401640(P6_SURF(0x4349b0));
    else
        sub_401640(P6_SURF(0x4349ac));
    sub_40aad0();
    sub_40b2d0();
    sub_40ba40();
    sub_401430();
    if (D32(0x417a04) == 0)
        sub_401650();
    sub_402770(1, 6, 0, 0xff, 1);
}

/* 0x40af80: ana menü ekranını çizer (MEGABALL yazıları, telif, sürüm, son skor) */
void sub_40af80(void)
{
    DDRect r;
    char sayi[20];
    char yazi[100];

    r.left = 0; r.top = 0; r.right = 0x280; r.bottom = 0x1e0;
    sub_402710(P6_SURF(0x4349ac), 0);
    if (D32(0x417a04) == 0)
        sub_402710(P6_SURF(0x4349b0), 0);
    sub_402710(P6_SURF(0x4349b4), 0);
    p6_blt(P6_SURF(0x4349b4), &r, P6_SURF(0x431fcc), &r);
    sub_40bd60(P6_SURF(0x4349b4));
    sub_40bd80(2);
    sub_402240(1);
    if (DU32(0x431cbc) != 0) {
        strcpy(yazi, metin(0x4179e8));                   /* "Last Score - " */
        crt_ultoa(DU32(0x431cbc), sayi, 10);
        strcat(yazi, sayi);
        sub_40c6b0(3, 0xa, (int32_t)strlen(yazi), yazi);
    }
    sub_402240(1);
    {   /* özgünde "V 1.09" (0x4179e0); kullanıcı isteğiyle recomp sürümü. 6 harften uzunsa sola kayar */
        static const char surum[] = "v" DXB_SURUM;
        int32_t n = (int32_t)sizeof surum - 1;
        sub_40c6b0(0x267 - (n > 6 ? (n - 6) * 4 : 0), 0xa, n, (char *)surum);
    }
    sub_402240(1);
    sub_40c6b0(0x1e5, 0x82, metin_uz(0x4179cc, 0x13), metin(0x4179cc));
    sub_402240(1);
    sub_40c6b0(3, 0x1d1, metin_uz(0x41798c, 0x3e), metin(0x41798c));                /* "Copyright ..." */
    sub_402240(1);
    sub_40c6b0(3, 0x1db, metin_uz(0x41791c, 0x6d), metin(0x41791c));                /* "You may freely distribute ..." */
    {   /* Türkçe: telif satırlarının üstüne çevirmen satırı (küçük yazı tipi) */
        const char *c = ek_metin("menu_cevirmen");
        if (c) { sub_402240(1); sub_40c6b0(3, 0x1c7, (int32_t)strlen(c), c); }
    }
    sub_40bd80(1);
    sub_402240(1);
    sub_40c720(0x13d, 0xd2, metin_uz(0x417904, 0x16), metin(0x417904));             /* "BASED ON ``MEGABALL``" */
    sub_402240(1);
    sub_40c720(0x13d, 0xfa, metin_uz(0x4178f0, 0x13), metin(0x4178f0));
    p6_blt(P6_SURF(0x4349ac), &r, P6_SURF(0x4349b4), &r);
    if (D32(0x417a04) == 0)
        p6_blt(P6_SURF(0x4349b0), &r, P6_SURF(0x4349b4), &r);
}

/* 0x40b1f0: ana menü kare işleyicisi (fare, menü, tık -> durum 1) */
void sub_40b1f0(void)
{
    int32_t x, y, t;

    if (D32(0x417a04) != 0)
        sub_402240(1);
    sub_401430();
    x = D32(0x434970);
    y = D32(0x434978);
    D32(0x431fd8) = x;
    D32(0x431fdc) = y;
    if (x > 0x257) { x = 0x257; D32(0x431fd8) = x; }
    if (x < 8) D32(0x431fd8) = 8;
    if (y > 0x1bf) D32(0x431fdc) = 0x1bf;
    sub_40ba40();
    if (D32(0x417a04) == 0)
        sub_401650();
    sub_402a50(0x30, 0x3f, 1);
    t = D32(0x434990);
    if (t == 1) {
        D32(0x431fc8) = t;
        D32(0x431fc4) = t;
        t = 0;
        D32(0x434990) = 0;
    }
    if (t == 2)
        D32(0x434990) = 0;
}

/* 0x40b2a0: ana menüde tuş: Ctrl+F1 -> bölüm düzenleyici (durum 2) */
void sub_40b2a0(int32_t c)
{
    uint8_t al = (uint8_t)c;
    if (al == 0x20)
        return;
    if (al == 0x70 && D32(0x434994) != 0) {
        D32(0x431fc8) = 1;
        D32(0x431fc4) = 2;
    }
}
