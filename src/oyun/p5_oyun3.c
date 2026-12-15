/* p5: oyun kodu 3 (0x407420-0x409410). Ayrıntılar: cozumleme/notlar_p5.md */
#include "oyun.h"

/* 433d18: sprite tanımı göstericileri, [küme 434968][262]. 0x2d baytlık tanım
 * (40be10/40c080 kurar): +0 yüzey, +8 en, +0xc boy, +0x14 kaynak RECT, +0x24 bayt, +0x28.
 * Bu parça yalnız yüzey/en/boy alanlarını okur. */
typedef struct p5_Sprite {
    DDSurf *yuzey;     /* +0x00 */
    int32_t a04;       /* +0x04 */
    int32_t w;         /* +0x08 */
    int32_t h;         /* +0x0c */
    int32_t a10;       /* +0x10 */
    DDRect  kaynak;    /* +0x14 */
    uint8_t a24;       /* +0x24 */
    int32_t a28;       /* +0x28 */
} p5_Sprite;

#define P5_SPRITE(kume, i) \
    ((p5_Sprite *)PSLOT(0x433d18u + ((uint32_t)(kume) * 262u + (uint32_t)(i)) * 4u))

/* Başka parçaların listelerinin düğümleri (yalnız bağ alanları gerekiyor; tüm alanlar int32) */
typedef struct p5_Dugum0c {          /* 431c38 ve 42cdb8 listeleri (0x14 bayt) */
    int32_t a[3];
    struct p5_Dugum0c *sonraki;      /* +0x0c */
    struct p5_Dugum0c *onceki;       /* +0x10 */
} p5_Dugum0c;
typedef struct p5_Dugum10 {          /* 42cdd8 listesi */
    int32_t a[4];
    struct p5_Dugum10 *sonraki;      /* +0x10 */
    struct p5_Dugum10 *onceki;       /* +0x14 */
} p5_Dugum10;
typedef struct p5_Dugum20 {          /* 42cbf8 listesi (0x28 bayt) */
    int32_t a[8];
    struct p5_Dugum20 *sonraki;      /* +0x20 */
    struct p5_Dugum20 *onceki;       /* +0x24 */
} p5_Dugum20;

/* Listenin sonuna yeni düğüm ekler; geçerli = yeni düğüm. malloc başarısızsa exit(1). */
#define P5_EKLE(T, GEC, BAS, SON) do {                                   \
        T *yeni_ = (T *)malloc(sizeof(T));                              \
        if (yeni_ != NULL) {                                            \
            yeni_->sonraki = NULL;                                      \
            yeni_->onceki = (T *)PSLOT(SON);                            \
            if (PSLOT(SON) != NULL) {                                   \
                ((T *)PSLOT(SON))->sonraki = yeni_;                     \
                PSLOT(SON) = yeni_;                                     \
                PSLOT(GEC) = yeni_;                                     \
            } else {                                                    \
                PSLOT(BAS) = yeni_;                                     \
                PSLOT(SON) = yeni_;                                     \
                PSLOT(GEC) = yeni_;                                     \
            }                                                           \
        } else {                                                        \
            exit(1);                                                    \
        }                                                               \
    } while (0)

/* Geçerli düğümü (boş olmamalı) çıkarır; geçerli = sonraki, yoksa önceki. */
#define P5_CIKAR(T, GEC, BAS, SON) do {                                  \
        T *d_ = (T *)PSLOT(GEC);                                        \
        if (d_->onceki != NULL) d_->onceki->sonraki = d_->sonraki;      \
        if (d_->sonraki != NULL) {                                      \
            d_->sonraki->onceki = d_->onceki;                           \
            PSLOT(GEC) = d_->sonraki;                                   \
        } else {                                                        \
            PSLOT(GEC) = d_->onceki;                                    \
        }                                                               \
        if ((void *)d_ == PSLOT(BAS)) PSLOT(BAS) = d_->sonraki;         \
        if ((void *)d_ == PSLOT(SON)) PSLOT(SON) = d_->onceki;          \
        free(d_);                                                       \
    } while (0)

#define KAPSUL ((P5_Kapsul *)PSLOT(0x431c50))
#define PARCA  ((P5_Parcacik *)PSLOT(0x42ca28))
#define TOP    ((P5_Top *)PSLOT(0x431c20))
#define TOPK   ((P5_Top *)PSLOT(0x431c98))
#define HUCRE  ((P5_Hucre *)PSLOT(0x42ca40))

/* tuğla ızgarası: 20x20 bayt, 0x42ca60 + satır*20 + sütun */
#define IZGARA(sutun, satir) D8(0x42ca60 + (satir) * 20 + (sutun))

/* cdq / xor / sub ile mutlak değer (INT_MIN kendisi kalır) */
int32_t p5_abs(int32_t v)
{
    uint32_t m = (uint32_t)(v >> 31);
    return (int32_t)(((uint32_t)v ^ m) - m);
}

/* Ses 'kimlik'i durdurup kapsülün x konumuna göre çalar (407420'de tekrarlanan dizi) */
void p5_kapsul_sesi(int32_t kimlik)
{
    sub_403210(kimlik, 0, sub_403550(KAPSUL->x), 0);
}

/* 0x407420: düşen kapsülleri hareket ettirir, duvardan sektirir, rakete değeni uygular */
void sub_407420(void)
{
    p5_Sprite *sp;
    int32_t lim, yari;

    PSLOT(0x431c50) = PSLOT(0x431c54);
    if (PSLOT(0x431c50) == NULL) return;

    for (;;) {
        KAPSUL->x += KAPSUL->dx;
        KAPSUL->y += KAPSUL->dy;
        KAPSUL->sayac++;
        if (KAPSUL->sayac > 20) {
            KAPSUL->dy++;
            KAPSUL->sayac = 0;
        }
        if (KAPSUL->x < 20) {
            KAPSUL->x = 20;
            KAPSUL->dx = p5_abs(KAPSUL->dx);
            sub_403370(4);
            sub_403210(4, 0, sub_403550(KAPSUL->x), 0);
        }
        sp = P5_SPRITE(D32(0x434968), KAPSUL->sprite);
        lim = 0x26b - sp->w;
        if (KAPSUL->x > lim) {
            KAPSUL->x = lim;
            KAPSUL->dx = -p5_abs(KAPSUL->dx);
            sub_403370(4);
            sub_403210(4, 0, sub_403550(KAPSUL->x), 0);
        }
        if (KAPSUL->y < 0) {
            KAPSUL->y = 0;
            KAPSUL->dy = p5_abs(KAPSUL->dy);
            sub_403370(4);
            sub_403210(4, 0, sub_403550(KAPSUL->x), 0);
        }
        sp = P5_SPRITE(D32(0x434968), KAPSUL->sprite);
        if (KAPSUL->y > 0x1de - sp->h) goto sil;   /* alttan düştü */

        yari = D32(0x431c78) / 2;                    /* raket eni / 2 */
        if (sub_40d5e0(D32(0x431c60) - yari + 5, D32(0x431c68),
                       D32(0x431c60) + yari - 5, D32(0x431c68) + 7,
                       KAPSUL->x, KAPSUL->y,
                       KAPSUL->x + sp->w, KAPSUL->y + sp->h) == 0)
            goto ilerle;

        DU32(0x431cbc) += 100;                       /* skor */
        switch ((uint32_t)KAPSUL->tur) {
        case 0:     /* fazladan can */
            D32(0x431c7c) = 0x3b9ac9ff;
            D32(0x431ca8)++;
            p5_kapsul_sesi(0xd);
            D32(0x431c6c) = 0;
            D32(0x431c8c) = 0;
            D32(0x431c90) = 0;
            break;
        case 1:
            p5_kapsul_sesi(8);
            sub_408930();
            break;
        case 2:
            p5_kapsul_sesi(8);
            sub_4084b0();
            break;
        case 3:
            p5_kapsul_sesi(8);
            D32(0x42ca20) = 1;
            D32(0x42ca38) = 0;
            break;
        case 4:
            p5_kapsul_sesi(8);
            sub_408260();
            break;
        case 5:
            p5_kapsul_sesi(8);
            D32(0x431c90) = 1;
            break;
        case 6:
            p5_kapsul_sesi(8);
            sub_408540();
            break;
        case 7:
            p5_kapsul_sesi(8);
            D32(0x431cb4) = 1;
            break;
        case 8:
            p5_kapsul_sesi(8);
            D32(0x431c6c) = 1;
            break;
        case 9:
            p5_kapsul_sesi(8);
            D32(0x431c8c) = 1;
            break;
        case 10:    /* raketi büyüt */
            sub_4086e0();
            p5_kapsul_sesi(0xa);
            sp = P5_SPRITE(D32(0x434968), D32(0x431c84));
            if (D32(0x431c78) < sp->w) {
                D32(0x431c78) = sp->w;
            } else {
                int32_t yeni = D32(0x431c78) + sp->w;
                D32(0x431c78) = yeni;
                if (yeni > sp->w * 4) D32(0x431c78) = sp->w * 4;
            }
            sub_406730();
            break;
        case 11:    /* raketi küçült */
            sub_4086e0();
            p5_kapsul_sesi(0xb);
            sp = P5_SPRITE(D32(0x434968), D32(0x431c84));
            if (D32(0x431c78) > sp->w) {
                D32(0x431c78) -= sp->w;
            } else {
                D32(0x431c78) = crt_ftol((double)sp->w * 0.5 /* 0x415238 */);
            }
            sub_406730();
            break;
        case 12:
            p5_kapsul_sesi(0xc);
            D32(0x431c80) = 1;
            break;
        case 13:
            sub_408990();
            break;
        case 14:
        case 15:
            p5_kapsul_sesi(9);
            D32(0x431c4c) = 1;
            break;
        case 16:    /* raket en küçük */
            sub_4086e0();
            p5_kapsul_sesi(0xb);
            sp = P5_SPRITE(D32(0x434968), D32(0x431c84));
            D32(0x431c78) = sp->w / 2;
            sub_406730();
            break;
        case 17:
            p5_kapsul_sesi(9);
            D32(0x42cdd0) = 1;
            break;
        case 18:
            p5_kapsul_sesi(9);
            D32(0x42cdcc) = 1;
            break;
        default:
            break;
        }
    sil:
        sub_407a90();
    ilerle:
        /* ÖZGÜN HATA: silmeden sonra geçerli zaten sonraki düğümdür; burada bir daha
         * ilerlendiği için silinen kapsülden sonraki kapsül bu karede atlanır. */
        if (PSLOT(0x431c50) == NULL) return;
        PSLOT(0x431c50) = KAPSUL->sonraki;
        if (PSLOT(0x431c50) == NULL) {
            PSLOT(0x431c50) = PSLOT(0x431c54);
            return;
        }
    }
}

/* 0x407a40: kapsülleri çizer */
void sub_407a40(void)
{
    PSLOT(0x431c50) = PSLOT(0x431c54);
    if (PSLOT(0x431c50) == NULL) return;
    for (;;) {
        sub_401140(KAPSUL->sprite, KAPSUL->x, KAPSUL->y);
        if (PSLOT(0x431c50) == NULL) return;
        PSLOT(0x431c50) = KAPSUL->sonraki;
        if (PSLOT(0x431c50) == NULL) {
            PSLOT(0x431c50) = PSLOT(0x431c54);
            return;
        }
    }
}

/* 0x407a90: geçerli kapsülü siler, kapsül sayacını (431cb8) azaltır */
void sub_407a90(void)
{
    if (PSLOT(0x431c50) != NULL)
        P5_CIKAR(P5_Kapsul, 0x431c50, 0x431c54, 0x431c58);
    D32(0x431cb8)--;
}

/* 0x407b00: oyun alanı içindeyse yeni parçacık ekler */
void sub_407b00(int32_t x, int32_t y, int32_t dx, int32_t dy, int32_t renk, int32_t yercekimi)
{
    if (x <= 0x14 || x >= 0x26b) return;
    if (y <= 0 || y >= 0x1df) return;

    P5_EKLE(P5_Parcacik, 0x42ca28, 0x42ca2c, 0x42ca30);
    PARCA->x = x;
    PARCA->y = y;
    PARCA->dx = dx;
    PARCA->dy = dy;
    PARCA->renk = renk;
    PARCA->yas = 0;
    PARCA->yas_sayac = 0;
    PARCA->yercekimi = yercekimi;
    PARCA->yc_sayac = 0;
}

/* 0x407bf0: parçacıkları hareket ettirir, yaşlandırır, alan dışına çıkanı/yaşlıyı siler */
void sub_407bf0(void)
{
    PSLOT(0x42ca28) = PSLOT(0x42ca2c);
    if (PSLOT(0x42ca28) == NULL) return;

    for (;;) {
        PARCA->x += PARCA->dx;
        PARCA->y += PARCA->dy;
        if (PARCA->yercekimi == 1) {
            PARCA->yc_sayac++;
            if (PARCA->yc_sayac > 5) {
                PARCA->dy++;
                PARCA->yc_sayac = 0;
            }
        }
        if (PARCA->x < 0x14 || PARCA->x > 0x26a || PARCA->y < 0 || PARCA->y > 0x1de) {
            goto sil;
        }
        PARCA->yas_sayac++;
        if (PARCA->yas_sayac > 4) {
            PARCA->yas_sayac = 0;
            PARCA->renk++;
            PARCA->yas++;
            if (PARCA->yas > 6) goto sil;
        }
        goto ilerle;
    sil:
        if (PSLOT(0x42ca28) == NULL) return;
        P5_CIKAR(P5_Parcacik, 0x42ca28, 0x42ca2c, 0x42ca30);
        /* ÖZGÜN HATA: silinenden sonraki parçacık bu karede atlanır (407420'deki gibi) */
    ilerle:
        if (PSLOT(0x42ca28) == NULL) return;
        PSLOT(0x42ca28) = PARCA->sonraki;
        if (PSLOT(0x42ca28) == NULL) {
            PSLOT(0x42ca28) = PSLOT(0x42ca2c);
            return;
        }
    }
}

/* 0x407db0: parçacıkları 41c728 yüzeyine 2x2 piksel olarak doğrudan yazar */
void sub_407db0(void)
{
    DDSurf *s;
    uint8_t *px, *p;
    int32_t pitch;
    uint8_t renk;

    PSLOT(0x42ca28) = PSLOT(0x42ca2c);
    if (PSLOT(0x42ca28) == NULL) return;

    /* GetSurfaceDesc + Lock (başarılı olana dek) */
    s = (DDSurf *)PSLOT(0x41c728);
    px = s->px;
    pitch = s->pitch;

    for (;;) {
        renk = (uint8_t)PARCA->renk;
        p = px + (intptr_t)PARCA->y * pitch + PARCA->x;
        p[0] = renk; p[1] = renk;
        p += pitch;
        p[0] = renk; p[1] = renk;
        sub_401200(PARCA->x, PARCA->y, PARCA->x + 2, PARCA->y + 2);

        if (PSLOT(0x42ca28) == NULL) break;
        PSLOT(0x42ca28) = PARCA->sonraki;
        if (PSLOT(0x42ca28) == NULL) {
            PSLOT(0x42ca28) = PSLOT(0x42ca2c);
            break;
        }
    }
    /* Unlock: hiçbir şey */
}

/* 0x407eb0: her topun x hızı ters çevrilmiş bir kopyasını ekler (çoklu top) */
void sub_407eb0(void)
{
    /* 1) topları geçici listeye (431c98) kopyala */
    PSLOT(0x431c20) = PSLOT(0x431c24);
    if (PSLOT(0x431c20) != NULL) {
        for (;;) {
            P5_EKLE(P5_Top, 0x431c98, 0x431c9c, 0x431ca0);
            {
                P5_Top *k = TOPK, *t = TOP;
                k->sprite = t->sprite;
                k->x = t->x;
                k->y = t->y;
                k->a08 = t->a08;
                k->a0c = t->a0c;
                k->dx = t->dx;
                k->dy = t->dy;
                k->a1c = t->a1c;
                k->a20 = t->a20;
                k->a24 = t->a24;
                k->yapisik = t->yapisik;
                k->a2c = t->a2c;
                k->a30 = t->a30;
            }
            if (TOPK->yapisik == 1) {
                TOPK->a20--;
                if (TOPK->a20 < 4) TOPK->a20 = 4;
            }
            TOPK->dx = -TOPK->dx;

            if (PSLOT(0x431c20) == NULL) break;
            PSLOT(0x431c20) = TOP->sonraki;
            if (PSLOT(0x431c20) == NULL) {
                PSLOT(0x431c20) = PSLOT(0x431c24);
                break;
            }
        }
    }

    /* 2) kopyaları top listesine ekle */
    PSLOT(0x431c98) = PSLOT(0x431c9c);
    if (PSLOT(0x431c98) == NULL) return;
    for (;;) {
        D32(0x42cbf0)++;                 /* top sayısı */
        P5_EKLE(P5_Top, 0x431c20, 0x431c24, 0x431c28);
        {
            P5_Top *t = TOP, *k = TOPK;
            t->sprite = k->sprite;
            t->x = k->x;
            t->y = k->y;
            t->a08 = k->a08;
            t->a0c = k->a0c;
            t->dx = k->dx;
            t->dy = k->dy;
            t->a1c = k->a1c;
            t->a20 = k->a20;
            t->a24 = k->a24;
            t->yapisik = k->yapisik;
            t->a2c = k->a2c;
            t->a30 = k->a30;
        }
        if (PSLOT(0x431c98) == NULL) break;
        PSLOT(0x431c98) = TOPK->sonraki;
        if (PSLOT(0x431c98) == NULL) {
            PSLOT(0x431c98) = PSLOT(0x431c9c);
            break;
        }
    }

    /* 3) geçici listeyi boşalt */
    while (PSLOT(0x431c98) != NULL)
        P5_CIKAR(P5_Top, 0x431c98, 0x431c9c, 0x431ca0);
}

/* Patlayıcı yayılım komşusu: 8 değilse 8 yap (boş/2 ise tuğla sayacını artır), yeniden çiz */
void p5_patlayici_yap(int32_t sutun, int32_t satir)
{
    uint8_t v = IZGARA(sutun, satir);
    if (v == 8) return;
    if (v == 0 || v == 2) D32(0x431c48)++;
    IZGARA(sutun, satir) = 8;
    sub_405ad0(sutun, satir, 0);
}

/* 0x408260: patlayıcı (8) tuğlaların dört komşusunu da patlayıcı yapar */
void sub_408260(void)
{
    int32_t sx, sy;

    for (sx = 0; sx < 0x14; sx++) {
        for (sy = 0; sy < 0x14; sy++) {
            if (IZGARA(sx, sy) != 8) continue;
            P5_EKLE(P5_Hucre, 0x42ca40, 0x42ca44, 0x42ca48);
            HUCRE->sx = sx;
            HUCRE->sy = sy;
        }
    }
    sub_40bd60((DDSurf *)PSLOT(0x4349b4));

    PSLOT(0x42ca40) = PSLOT(0x42ca44);
    if (PSLOT(0x42ca40) == NULL) return;
    for (;;) {
        sx = HUCRE->sx;
        sy = HUCRE->sy;
        if (sx > 0) p5_patlayici_yap(sx - 1, sy);
        if (sx < 0x13) p5_patlayici_yap(sx + 1, sy);
        if (sy > 0) p5_patlayici_yap(sx, sy - 1);
        if (sy < 0x13) p5_patlayici_yap(sx, sy + 1);

        if (PSLOT(0x42ca40) == NULL) break;
        PSLOT(0x42ca40) = HUCRE->sonraki;
        if (PSLOT(0x42ca40) == NULL) {
            PSLOT(0x42ca40) = PSLOT(0x42ca44);
            break;
        }
    }
    while (PSLOT(0x42ca40) != NULL)
        P5_CIKAR(P5_Hucre, 0x42ca40, 0x42ca44, 0x42ca48);
}

/* 0x4084b0: tuğla türlerini dönüştürür (2/0x15 -> 0x14, 7 -> 6, 3/4 -> 5) */
void sub_4084b0(void)
{
    int32_t sx, sy;
    uint8_t v;

    D32(0x42cdd0) = 0;
    sub_40bd60((DDSurf *)PSLOT(0x4349b4));
    for (sx = 0; sx < 0x14; sx++) {
        for (sy = 0; sy < 0x14; sy++) {
            v = IZGARA(sx, sy);
            if (v == 2 || v == 0x15) {
                if (v == 2) D32(0x431c48)++;
                IZGARA(sx, sy) = 0x14;
                sub_405ad0(sx, sy, 0);
            }
            if (IZGARA(sx, sy) == 7) {
                IZGARA(sx, sy) = 6;
                sub_405ad0(sx, sy, 0);
            }
            v = IZGARA(sx, sy);
            if (v == 3 || v == 4) {
                IZGARA(sx, sy) = 5;
                sub_405ad0(sx, sy, 0);
            }
        }
    }
}

/* 0x408540: tüm patlayıcı (8) tuğlaları vurur; vurulan her biri için skor +4 */
void sub_408540(void)
{
    int32_t sx, sy;

    for (sx = 0; sx < 0x14; sx++) {
        for (sy = 0; sy < 0x14; sy++) {
            if (IZGARA(sx, sy) == 8) {
                if (sub_405c80(sx, sy) != 0) DU32(0x431cbc) += 4;
            }
        }
    }
}

/* 0x408580: tüm topları ateş topu (sprite 0x3d) yapar */
void sub_408580(void)
{
    PSLOT(0x431c20) = PSLOT(0x431c24);
    if (PSLOT(0x431c20) == NULL) return;
    for (;;) {
        TOP->sprite = 0x3d;
        if (PSLOT(0x431c20) == NULL) return;
        PSLOT(0x431c20) = TOP->sonraki;
        if (PSLOT(0x431c20) == NULL) {
            PSLOT(0x431c20) = PSLOT(0x431c24);
            return;
        }
    }
}

/* 0x4085d0: tuğlaları bir satır aşağı kaydırır (altı boş olanları); değiştiyse alanı yeniden çizer */
void sub_4085d0(void)
{
    DDRect r;
    int32_t degisti = 0;
    int32_t sx, sy, n;
    uint32_t a;
    uint8_t v;

    sub_403370(0x14);
    sub_403210(0x14, 0, 0, 0);

    for (sx = 0; sx < 0x14; sx++) {
        a = 0x42cbc8 + sx;               /* satır 18 */
        for (n = 0x13; n != 0; n--) {
            v = D8(a);
            if (v != 0 && D8(a + 0x14) == 0) {
                D8(a + 0x14) = v;
                D8(a) = 0;
                degisti = 1;
            }
            a -= 0x14;
        }
    }
    if (degisti != 1) return;

    r.left = 0x14;
    r.top = 0x32;
    r.right = 0x26c;
    r.bottom = 0x15e;
    /* 4349b4->Blt(&r, 431fcc, &r, DDBLT_WAIT, NULL) */
    dds_blt((DDSurf *)PSLOT(0x4349b4), &r, (DDSurf *)PSLOT(0x431fcc), &r, DDBLT_WAIT, 0);
    sub_40bd60((DDSurf *)PSLOT(0x4349b4));
    for (sx = 0; sx < 0x14; sx++) {
        for (sy = 0; sy < 0x14; sy++) {
            if (IZGARA(sx, sy) != 0) sub_405ad0(sx, sy, 1);
        }
    }
    sub_401350(r.left, r.top, r.right, r.bottom);
}

/* 0x4086e0: rakete yapışık topları bırakır */
void sub_4086e0(void)
{
    PSLOT(0x431c20) = PSLOT(0x431c24);
    if (PSLOT(0x431c20) == NULL) return;
    for (;;) {
        if (TOP->yapisik == 1) {
            TOP->yapisik = 0;
            sub_405710();
        }
        if (PSLOT(0x431c20) == NULL) return;
        PSLOT(0x431c20) = TOP->sonraki;
        if (PSLOT(0x431c20) == NULL) {
            PSLOT(0x431c20) = PSLOT(0x431c24);
            return;
        }
    }
}

/* 0x408740: skor değiştiyse üst çubuğu yeniden çizer */
void sub_408740(void)
{
    if (D32(0x431c7c) == D32(0x431cbc)) return;
    if (DU32(0x431cbc) > 0x3b9ac9ffu) D32(0x431cbc) = 0;
    sub_408770();
    D32(0x431c7c) = D32(0x431cbc);
}

/* 0x408770: skor yazısını ve kalan can simgelerini çizer */
void sub_408770(void)
{
    char buf[20];
    DDRect r;
    int32_t uzunluk, n, i, x, y;

    crt_ultoa(DU32(0x431cbc), buf, 10);
    uzunluk = (int32_t)strlen(buf);

    r.left = 0x14;
    r.top = 0;
    r.right = uzunluk * 35 + 0x14;
    r.bottom = 0x20;
    dds_bltfast((DDSurf *)PSLOT(0x4349b4), 0x14, 0, (DDSurf *)PSLOT(0x431fcc), &r, 0x10);
    sub_40bd60((DDSurf *)PSLOT(0x4349b4));
    sub_40c6b0(0x1e, 0x1f, uzunluk, buf);
    sub_401350(r.left, r.top, r.right, r.bottom);

    n = D32(0x431ca8);
    if (n > 10) n = 10;
    r.left = 0x256 - n * 22;
    r.top = 0;
    r.right = 0x26c;
    r.bottom = 0x10;
    dds_bltfast((DDSurf *)PSLOT(0x4349b4), r.left, 0, (DDSurf *)PSLOT(0x431fcc), &r, 0x10);

    x = 0x256;
    y = 2;
    if (D32(0x431ca8) > 0x14) D32(0x431ca8) = 0x14;
    for (i = 1; i <= D32(0x431ca8) - 1; i++) {
        sub_40bd90(0x1f, x, y);
        x -= 0x16;
        if (i == 10) {
            x = 0x256;
            y += 8;
        }
    }
    sub_401350(r.left, r.top, r.right, r.bottom);
}

/* 0x408900: kırılabilir tuğla sayısı (0 ve 2 dışındakiler) */
int32_t sub_408900(void)
{
    int32_t sayi = 0, sx, sy;
    uint8_t v;

    for (sx = 0; sx < 0x14; sx++) {
        for (sy = 0; sy < 0x14; sy++) {
            v = IZGARA(sx, sy);
            if (v != 0 && v != 2) sayi++;
        }
    }
    return sayi;
}

/* 0x408930: sonraki bölüme geçer (49'u geçerse ya da tuğla yoksa oyun biter) */
void sub_408930(void)
{
    int32_t bolum = D32(0x42ca54) + 1;
    D32(0x42ca5c) = 1;
    D32(0x431cc0) = 1;
    D32(0x42ca54) = bolum;
    if (bolum > 0x31) {
        D32(0x431fc8) = 1;
        D32(0x431fc4) = 3;
    } else {
        sub_405a70();
    }
    if (sub_408900() <= 0) {
        D32(0x431ca8) = 0;
        D32(0x431fc8) = 1;
        D32(0x431fc4) = 3;
    }
}

/* 0x408990: can kaybı (raket öldü) */
void sub_408990(void)
{
    D32(0x431c7c) = 0x3b9ac9ff;
    D32(0x431ca8)--;
    sub_403370(0xe);
    sub_403210(0xe, 0, sub_403550(D32(0x42cdec)), 0);
    D32(0x42ca5c) = 1;
}

/* 0x4089e0: oyun bitti */
void sub_4089e0(void)
{
    sub_402240(0x1e);
    D32(0x431fc8) = 1;
    D32(0x431fc4) = 3;
}

/* 0x408a00: bölüm/can başlangıcı: arka plan (mbbkgrnd.pcx), bayraklar, raket ve ilk top */
void sub_408a00(void)
{
    p5_Sprite *sp;

    D32(0x431c48) = sub_408900();
    sub_40aad0();
    sub_4023e0((const char *)DPTR(0x4163cc));   /* "mbbkgrnd.pcx" */
    sub_402770(1, 6, 0, 0xff, 1);
    D32(0x431c8c) = 0;
    D32(0x431c6c) = 0;
    D32(0x42ca20) = 0;
    D32(0x431c4c) = 0;
    D32(0x42cdcc) = 0;
    D32(0x431c80) = 0;
    D32(0x431c90) = 0;
    D32(0x431cb4) = 0;
    D32(0x42ca38) = 0;
    D32(0x42cdd0) = 0;
    D32(0x42cdd4) = 0;
    sub_403370(0x15);
    D32(0x42cdc8) = 2;
    D32(0x42cdec) = D32(0x434970) - D32(0x431c78) / 2;
    D32(0x431cb0) = 0;
    D32(0x431c70) = 0;
    D32(0x42cc08) = 0;
    D32(0x431c18) = 0;
    D32(0x42cdf0) = 0x1c2;
    D32(0x431c60) = 0;
    sp = P5_SPRITE(D32(0x434968), 0x44);
    D32(0x431c68) = 0;
    D32(0x431c84) = 0x44;
    D32(0x42cbf0) = 0;
    D32(0x431c78) = sp->w;
    D32(0x431cb8) = 0;
    D32(0x431cac) = 0;
    D32(0x431c88) = 0;
    D32(0x42cde8) = 0;
    sub_404d70();
    TOP->yapisik = 1;
    D32(0x431cc0) = 0;
    D32(0x42ca5c) = 0;
}

/* 0x408b40: bölüm sonu/can kaybı geçişi: (gerekirse) paleti griye çevirip söndürür, temizler, yeniden başlatır */
void sub_408b40(void)
{
    uint32_t a;
    uint32_t t;

    if (D32(0x42ca5c) != 1) return;

    if (D32(0x431cc0) == 0) {
        /* 42c548'deki 256 girdilik paleti griye çevir: (r+g+b)/3 */
        a = 0x42c549;
        do {
            t = (uint32_t)D8(a - 1) + D8(a + 1) + D8(a);
            a += 4;
            t = (uint32_t)((int32_t)t / 3);
            D8(a - 5) = (uint8_t)t;
            D8(a - 4) = (uint8_t)t;
            D8(a - 3) = (uint8_t)t;
        } while (a <= 0x42c945);
        sub_402770(1, 3, 0, 0xff, 1);
    }
    sub_402770(1, 6, 0, 0xff, 0);
    sub_402710((DDSurf *)PSLOT(0x4349b4), 0);
    sub_402710((DDSurf *)PSLOT(0x4349ac), 0);
    memset(DPTR(0x42cc10), 0, 0x64 * 4);
    sub_408fd0();
    sub_401000();
    if (D32(0x431fc4) == 3) return;
    if (D32(0x431ca8) < 1) {
        sub_4089e0();
        return;
    }
    sub_408a00();
}

/* 0x408c20: saatli bomba: süre dolunca son tuğlayı patlatır, yoksa tik-tak sesini ayarlar */
void sub_408c20(void)
{
    int32_t kalan, v, i;
    int32_t px, py, bx, by;   /* patlama yeri: piksel ve ızgara */
    int32_t sx, sy, ax, ay;
    int32_t adet, r1, r2, r3, r4, dx, dy;
    p5_Sprite *sp;
    int32_t w, h, x, y, kl, kt, kr;

    if (D32(0x42cdd4) == 0) {
        v = sub_40ae20(0x4e20);
        D32(0x42cdd4) = (int32_t)((uint32_t)v + plat_ticks_ms() + 0x9c40u);
    }
    kalan = (int32_t)((uint32_t)D32(0x42cdd4) - plat_ticks_ms());
    if (kalan >= 1) {
        v = kalan / 2;
        if (v < 3) v = 3;
        sub_4032b0(0x15, 0, 0, v / -3);
        return;
    }

    sub_403370(0x15);
    sub_403210(0x16, 0, 0, 0);

    /* ÖZGÜN HATA: hiç tuğla yoksa bu dört değer ilklenmemiş yığın değerleriyle
     * kullanılır (px ilk değerini bx'in yığın gözünden alır). Burada 0 verildi. */
    bx = 0; by = 0; px = 0; py = 0;
    for (sx = 0, ax = 0x23; ax < 0x27b; sx++, ax += 0x1e) {
        for (sy = 0, ay = 0x39; ay < 0x165; sy++, ay += 0xf) {
            v = (int32_t)DS8(0x42ca60 + sx + sy * 20);
            if (v != 0 && v != 2) {
                bx = sx;
                by = sy;
                px = ax;
                py = ay;
            }
        }
    }
    sub_406410(bx, by);
    sub_406d30(px, py);

    adet = (D32(0x4349c8) != 0) ? 0xf : 0x1e;
    for (i = adet; i != 0; i--) {
        r1 = sub_40ae20(0xb);
        dy = 4 - r1;
        r2 = sub_40ae20(0xe);
        dx = 6 - r2;
        r3 = sub_40ae20(0xf);
        r3 += py - 7;
        r4 = sub_40ae20(0x1e);
        r4 += px - 0xf;
        sub_407b00(r4, r3, dx, dy, 0x10, 1);
    }

    sub_40bd70(2);
    sp = P5_SPRITE(D32(0x434968), 1);
    w = sp->w;
    h = sp->h;
    y = py - h;
    x = px - w / 2;
    kl = 0;
    kr = w;
    kt = 0;
    if (x < 0) {
        kl = p5_abs(x);
        x = 0;
    }
    if (x + w > 0x27f) kr += 0x27f - x - w;
    if (y < 0) {
        kt = p5_abs(y);
        y = 0;
    }
    if (y + h > 0x1df) h += 0x1df - y - h;

    D32(0x42cdb0) = x;      /* hedef x */
    D32(0x42cdc8) = y;      /* hedef y */
    D32(0x42cda4) = kt;     /* kaynak RECT 42cda0: left, top, right, bottom */
    D32(0x42cdac) = h;
    D32(0x42cda0) = kl;
    D32(0x42cda8) = kr;
    D32(0x431cb0) = 4;      /* patlama resmi 4 kare çizilecek */
    D32(0x42cdd4) = 0;
    sub_40bd70(0);
}

/* 0x408ed0: patlama resmini (sprite kümesi 2, dizin 1) çizer, sayacı azaltır */
void sub_408ed0(void)
{
    p5_Sprite *sp;
    int32_t x, y;

    if (D32(0x431cb0) <= 0) return;
    sub_40bd70(2);
    sp = P5_SPRITE(D32(0x434968), 1);
    dds_bltfast((DDSurf *)PSLOT(0x41c728), D32(0x42cdb0), D32(0x42cdc8),
                sp->yuzey, (const DDRect *)DPTR(0x42cda0), 0x11);
    x = D32(0x42cdb0);
    y = D32(0x42cdc8);
    sub_401200(x, y, D32(0x42cda8) + x, D32(0x42cdac) + y);
    sub_40bd70(0);
    D32(0x431cb0)--;
}

/* 0x408f70: oyundan çıkış: a != 0 ise ekranı karartır, sesleri/müziği durdurur; sonra listeleri boşaltır */
void sub_408f70(int32_t a)
{
    if (a != 0) {
        if (D32(0x42ca5c) == 0) sub_402770(1, 6, 0, 0xff, 0);
        sub_402710((DDSurf *)PSLOT(0x4349b4), 0);
        sub_402710((DDSurf *)PSLOT(0x4349ac), 0);
        sub_402f90();
        sub_40bcc0();
        sub_402200();
    }
    sub_408fd0();
}

/* 0x408fd0: tüm oyun nesnesi listelerini boşaltır */
void sub_408fd0(void)
{
    while (sub_4093b0(0x42cdd8) != 0) {}
    while (sub_409350(0x431c20) != 0) {}
    while (sub_4092f0(0x42cbf8) != 0) {}
    while (sub_409290(0x431c38) != 0) {}
    while (sub_409230(0x431c50) != 0) {}

    while (PSLOT(0x42ca28) != NULL)
        P5_CIKAR(P5_Parcacik, 0x42ca28, 0x42ca2c, 0x42ca30);
    while (PSLOT(0x431c98) != NULL)
        P5_CIKAR(P5_Top, 0x431c98, 0x431c9c, 0x431ca0);
    while (PSLOT(0x42ca40) != NULL)
        P5_CIKAR(P5_Hucre, 0x42ca40, 0x42ca44, 0x42ca48);
    while (PSLOT(0x42cdb8) != NULL)
        P5_CIKAR(p5_Dugum0c, 0x42cdb8, 0x42cdbc, 0x42cdc0);
}

/* 0x409230: (431c50 kapsül listesi) geçerli düğümü siler */
int32_t sub_409230(uint32_t liste)
{
    if (PSLOT(liste) == NULL) return 0;
    P5_CIKAR(P5_Kapsul, liste, liste + 4, liste + 8);
    return 1;
}

/* 0x409290: (431c38 listesi, bağlar +0xc/+0x10) geçerli düğümü siler */
int32_t sub_409290(uint32_t liste)
{
    if (PSLOT(liste) == NULL) return 0;
    P5_CIKAR(p5_Dugum0c, liste, liste + 4, liste + 8);
    return 1;
}

/* 0x4092f0: (42cbf8 listesi, bağlar +0x20/+0x24) geçerli düğümü siler */
int32_t sub_4092f0(uint32_t liste)
{
    if (PSLOT(liste) == NULL) return 0;
    P5_CIKAR(p5_Dugum20, liste, liste + 4, liste + 8);
    return 1;
}

/* 0x409350: (431c20 top listesi) geçerli düğümü siler */
int32_t sub_409350(uint32_t liste)
{
    if (PSLOT(liste) == NULL) return 0;
    P5_CIKAR(P5_Top, liste, liste + 4, liste + 8);
    return 1;
}

/* 0x4093b0: (42cdd8 listesi, bağlar +0x10/+0x14) geçerli düğümü siler */
int32_t sub_4093b0(uint32_t liste)
{
    if (PSLOT(liste) == NULL) return 0;
    P5_CIKAR(p5_Dugum10, liste, liste + 4, liste + 8);
    return 1;
}
