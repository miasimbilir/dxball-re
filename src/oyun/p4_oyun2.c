#include "oyun.h"

/*
 * p4: oynanış kodu 2 (0x405c80–0x407420).
 * Tuğla ızgarası: DS8(0x42ca60 + satir * 20 + sutun), 20x20; tuğla pikseli x = sutun*30+20, y = satir*15+50.
 * 0x42cc10: aynı düzende "patlama animasyonu var" bayt ızgarası.
 */

#define P4_SPR(n) ((P4Sprite *)PSLOT(0x433d18 + (D32(0x434968) * 262 + (n)) * 4))

/* 0x431c38 kuyruğunun sonuna düğüm ekler (405c80 ve 406410'daki satır içi kod) */
void p4_zincir_ekle(int32_t sutun, int32_t satir)
{
    P4Zincir *n;
    D32(0x431cc4) = 1;
    n = (P4Zincir *)malloc(sizeof(P4Zincir));
    if (n == NULL) {
        exit(1);
    }
    n->sonraki = NULL;
    n->onceki = (P4Zincir *)PSLOT(0x431c40);
    if (PSLOT(0x431c40) != NULL) {
        ((P4Zincir *)PSLOT(0x431c40))->sonraki = n;
        PSLOT(0x431c40) = n;
        PSLOT(0x431c38) = n;
    } else {
        PSLOT(0x431c3c) = n;
        PSLOT(0x431c40) = n;
        PSLOT(0x431c38) = n;
    }
    ((P4Zincir *)PSLOT(0x431c38))->tur = 1;
    ((P4Zincir *)PSLOT(0x431c38))->sutun = sutun;
    ((P4Zincir *)PSLOT(0x431c38))->satir = satir;
}

/* 0x42cbf8 listesinin sonuna yeni P4Anim ekler (406070 ve 4064b0'daki satır içi kod) */
P4Anim *p4_anim_ekle(void)
{
    P4Anim *n = (P4Anim *)malloc(sizeof(P4Anim));
    if (n == NULL) {
        exit(1);
    }
    n->sonraki = NULL;
    n->onceki = (P4Anim *)PSLOT(0x42cc00);
    if (PSLOT(0x42cc00) != NULL) {
        ((P4Anim *)PSLOT(0x42cc00))->sonraki = n;
        PSLOT(0x42cc00) = n;
        PSLOT(0x42cbf8) = n;
    } else {
        PSLOT(0x42cbfc) = n;
        PSLOT(0x42cc00) = n;
        PSLOT(0x42cbf8) = n;
    }
    return n;
}

/* 0x42cbf8'deki düğümü listeden çıkarır; geçerli = sonraki, yoksa önceki */
void p4_anim_sil(P4Anim *a)
{
    if (a->onceki != NULL) {
        a->onceki->sonraki = a->sonraki;
    }
    if (a->sonraki != NULL) {
        a->sonraki->onceki = a->onceki;
        PSLOT(0x42cbf8) = a->sonraki;
    } else {
        PSLOT(0x42cbf8) = a->onceki;
    }
    if (a == (P4Anim *)PSLOT(0x42cbfc)) {
        PSLOT(0x42cbfc) = a->sonraki;
    }
    if (a == (P4Anim *)PSLOT(0x42cc00)) {
        PSLOT(0x42cc00) = a->onceki;
    }
    free(a);
}

/* 0x42cdd8 listesine mermi ekler (406af0'daki satır içi kod) */
P4Mermi *p4_mermi_ekle(void)
{
    P4Mermi *n = (P4Mermi *)malloc(sizeof(P4Mermi));
    if (n == NULL) {
        exit(1);
    }
    n->sonraki = NULL;
    n->onceki = (P4Mermi *)PSLOT(0x42cde0);
    if (PSLOT(0x42cde0) != NULL) {
        ((P4Mermi *)PSLOT(0x42cde0))->sonraki = n;
        PSLOT(0x42cde0) = n;
        PSLOT(0x42cdd8) = n;
    } else {
        PSLOT(0x42cddc) = n;
        PSLOT(0x42cde0) = n;
        PSLOT(0x42cdd8) = n;
    }
    return n;
}

/* 0x405c80: (sutun, satir) tuğlasına vuruş; türüne göre kırar/dönüştürür, ses + parçacık. 1: puan say */
int32_t sub_405c80(int32_t sutun, int32_t satir)
{
    int32_t sonuc = 1;
    int32_t pan = sub_403550(sutun * 30 + 0x14);
    int8_t *hucre = (int8_t *)DPTR(0x42ca60 + sutun + satir * 20);
    int32_t v = *hucre;
    int32_t i, r1, r2, r3, r4;

    if ((uint32_t)v > 0x16) {
        *hucre = 0;
        goto ciz;
    }
    switch (v) {
    case 0:
        break;
    case 2:     /* 405cdc */
        sub_4064b0(sutun, satir, (uint8_t)v, 1);
        if (D32(0x431c90) != 0) {
            *hucre = 0;
        } else {
            sonuc = 0;
        }
        sub_403370(3);
        sub_403210(3, 0, pan, 0);
        break;
    case 3:     /* 405d21 */
        sub_4064b0(sutun, satir, (uint8_t)v, 1);
        *hucre = 4;
        if (D32(0x431c90) != 0) {
            *hucre = 0;
            D32(0x431c48) = D32(0x431c48) - 1;
        }
        sub_403370(1);
        sub_403210(1, 0, pan, 0);
        break;
    case 4:     /* 405d6a */
        sub_4064b0(sutun, satir, (uint8_t)v, 1);
        *hucre = 5;
        if (D32(0x431c90) != 0) {
            *hucre = 0;
            D32(0x431c48) = D32(0x431c48) - 1;
        }
        sub_403370(1);
        sub_403210(1, 0, pan, 0);
        break;
    case 7:     /* 405db3 */
        sub_4064b0(sutun, satir, (uint8_t)v, 1);
        *hucre = 6;
        if (D32(0x431c90) != 0) {
            *hucre = 0;
            D32(0x431c48) = D32(0x431c48) - 1;
        }
        sub_403370(0x13);
        sub_403210(0x13, 0, pan, 0);
        for (i = (D32(0x4349c8) != 0) ? 4 : 8; i != 0; i--) {
            r1 = sub_40ae20(5);
            r2 = sub_40ae20(5);
            r3 = sub_40ae20(0xf);
            r4 = sub_40ae20(0x1e);
            sub_407b00(r4 + sutun * 30 + 0x14, r3 + satir * 15 + 0x32, 2 - r2, 2 - r1, 0x77, 1);
        }
        break;
    case 8:     /* 405ec5: patlayan tuğla, zincir kuyruğuna */
        p4_zincir_ekle(sutun, satir);
        break;
    case 21:    /* 405f67 */
        sub_4064b0(sutun, satir, (uint8_t)v, 1);
        *hucre = 2;
        if (D32(0x431c90) != 0) {
            *hucre = 0;
        }
        sub_403370(1);
        sub_403210(1, 0, pan, 0);
        D32(0x431c48) = D32(0x431c48) - 1;
        break;
    default:    /* 1, 5, 6, 9..20, 22: 405f40 */
        sub_4064b0(sutun, satir, (uint8_t)v, 0);
        *hucre = 0;
        sub_403370(7);
        sub_403210(7, 0, pan, 0);
        D32(0x431c48) = D32(0x431c48) - 1;
        break;
    }
ciz:
    sub_40bd60(PSLOT(0x4349b4));
    sub_405ad0(sutun, satir, 0);
    return sonuc;
}

/* 0x406020: tuğla animasyon listesini (0x42cbf8) bir adım ilerletir */
void sub_406020(void)
{
    P4Anim *a = (P4Anim *)PSLOT(0x42cbfc);
    PSLOT(0x42cbf8) = a;
    if (a == NULL) {
        return;
    }
    for (;;) {
        if (a->tur == 1) {
            sub_406140();
            a = (P4Anim *)PSLOT(0x42cbf8);
        } else if (a->tur == 2) {
            sub_4065e0();
            a = (P4Anim *)PSLOT(0x42cbf8);
        }
        if (a == NULL) {
            break;
        }
        a = a->sonraki;
        PSLOT(0x42cbf8) = a;
        if (a == NULL) {
            PSLOT(0x42cbf8) = PSLOT(0x42cbfc);
            break;
        }
    }
}

/* 0x406070: patlayan tuğla animasyonu başlatır (tür 1) */
void sub_406070(int32_t sutun, int32_t satir)
{
    P4Anim *a;
    p4_anim_ekle();
    a = (P4Anim *)PSLOT(0x42cbf8);
    a->tur = 1;
    a->kare = 0x16;
    a->x = sutun * 30 + 0x14;
    a->y = satir * 15 + 0x32;
    a->sayac = 8;
    a->gecikme = 0;
    a->tik = 0;
    D8(0x42cc10 + sutun + satir * 20) = 1;
}

/* 0x406140: tür 1 animasyon adımı: 5. adımda komşuları zincire ekler, bitince siler */
void sub_406140(void)
{
    P4Anim *a = (P4Anim *)PSLOT(0x42cbf8);
    int32_t sutun, satir, k;
    int8_t *hucre;
    DDRect r;

    a->tik = a->tik + 1;
    a = (P4Anim *)PSLOT(0x42cbf8);
    if (a->tik < a->gecikme) {
        return;
    }
    a->sayac = a->sayac - 1;
    a = (P4Anim *)PSLOT(0x42cbf8);
    if (a->sayac == 5) {
        sutun = (a->x - 0x14) / 30;
        satir = (a->y - 0x32) / 15;
        hucre = (int8_t *)DPTR(0x42ca60 + sutun + satir * 20);
        if (*hucre == 8) {
            k = satir - 1;
            if (k >= 0) {
                sub_406410(sutun, k);
                if (sutun - 1 >= 0) sub_406410(sutun - 1, k);
                if (sutun + 1 < 0x14) sub_406410(sutun + 1, k);
                a = (P4Anim *)PSLOT(0x42cbf8);
            }
            k = satir + 1;
            if (k < 0x14) {
                sub_406410(sutun, k);
                if (sutun - 1 >= 0) sub_406410(sutun - 1, k);
                if (sutun + 1 < 0x14) sub_406410(sutun + 1, k);
                a = (P4Anim *)PSLOT(0x42cbf8);
            }
            if (sutun - 1 >= 0) {
                sub_406410(sutun - 1, satir);
                a = (P4Anim *)PSLOT(0x42cbf8);
            }
            if (sutun + 1 < 0x14) {
                sub_406410(sutun + 1, satir);
                a = (P4Anim *)PSLOT(0x42cbf8);
            }
        }
        if (*hucre != 0 && *hucre != 2) {
            D32(0x431c48) = D32(0x431c48) - 1;
        }
        *hucre = 0;
    }
    if (a->sayac > 0) {
        /* 4063a5 */
        sub_40bd60(PSLOT(0x41c728));
        a = (P4Anim *)PSLOT(0x42cbf8);
        if (D32(0x4349c8) != 0) {
            sub_401140(a->kare, a->x, a->y);
        } else {
            sub_40bdd0(a->kare, a->x, a->y);
        }
        a = (P4Anim *)PSLOT(0x42cbf8);
        a->kare = a->kare + 1;
        ((P4Anim *)PSLOT(0x42cbf8))->tik = 0;
        return;
    }
    /* bitti: arka plandan tuğla yerini geri kopyala */
    r.left = a->x;
    r.top = a->y;
    r.right = a->x + 0x1e;
    r.bottom = a->y + 0xf;
    dds_bltfast((DDSurf *)PSLOT(0x4349b4), a->x, a->y, (DDSurf *)PSLOT(0x431fcc), &r, 0x10);
    sub_401280(r.left, r.top, r.right, r.bottom);
    a = (P4Anim *)PSLOT(0x42cbf8);
    sutun = (a->x - 0x14) / 30;
    satir = (a->y - 0x32) / 15;
    D8(0x42cc10 + sutun + satir * 20) = 0;
    if (a == NULL) {
        return;
    }
    p4_anim_sil(a);
}

/* 0x406410: (sutun, satir)'da tuğla varsa zincir kuyruğuna ekler */
void sub_406410(int32_t sutun, int32_t satir)
{
    if (D8(0x42ca60 + sutun + satir * 20) == 0) {
        return;
    }
    p4_zincir_ekle(sutun, satir);
}

/* 0x4064b0: vurulan tuğla parıltısı (tür 2). kip 0: tuğla kırıldı (kapsül şansı), kip 1: dayanıklı tuğla */
void sub_4064b0(int32_t sutun, int32_t satir, int32_t renk, int32_t kip)
{
    P4Anim *a;
    p4_anim_ekle();
    a = (P4Anim *)PSLOT(0x42cbf8);
    a->tur = 2;
    if (kip == 0) {
        a->x = sutun;
        a->y = satir;
        a->renk = (uint8_t)renk;
        a->sayac = 3;
        a->kare = 0x14;
        a->gecikme = 2;
        a->tik = 2;
        sub_406ef0(sutun, satir, D32(0x431c34), D32(0x431c30));
        return;
    }
    a->x = sutun;
    a->y = satir;
    a->renk = (uint8_t)renk;
    a->sayac = 2;
    a->kare = 0x13;
    a->gecikme = 2;
    a->tik = 2;
}

/* 0x4065e0: tür 2 animasyon adımı: tuğlayı yeniden çizip parıltı karesini bindirir, bitince siler */
void sub_4065e0(void)
{
    P4Anim *a = (P4Anim *)PSLOT(0x42cbf8);
    int32_t sol = a->x * 30 + 0x14;
    int32_t ust, sag, alt;

    a->tik = a->tik + 1;
    sag = sol + 0x1e;
    ust = a->y * 15 + 0x32;
    a = (P4Anim *)PSLOT(0x42cbf8);
    alt = ust + 0xf;
    if (a->tik < a->gecikme) {
        return;
    }
    a->sayac = a->sayac - 1;
    a = (P4Anim *)PSLOT(0x42cbf8);
    if (a->sayac <= 0) {
        sub_40bd60(PSLOT(0x4349b4));
        a = (P4Anim *)PSLOT(0x42cbf8);
        sub_405ad0(a->x, a->y, 0);
        a = (P4Anim *)PSLOT(0x42cbf8);
        if (a != NULL) {
            p4_anim_sil(a);
        }
    } else {
        sub_40bd60(PSLOT(0x4349b4));
        a = (P4Anim *)PSLOT(0x42cbf8);
        sub_405ad0(a->x, a->y, 0);
        a = (P4Anim *)PSLOT(0x42cbf8);
        sub_40bd90(a->kare, sol, ust);
        a = (P4Anim *)PSLOT(0x42cbf8);
        a->kare = a->kare + 1;
        ((P4Anim *)PSLOT(0x42cbf8))->tik = 0;
    }
    sub_401280(sol, ust, sag, alt);
}

/* 0x406730: raketi fareye göre konumlar, kenarlara sıkıştırır, gerekirse imleci geri taşır */
void sub_406730(void)
{
    int32_t fare = D32(0x434970);
    int32_t yari = D32(0x431c78) / 2;
    int32_t x = fare;
    int32_t sinir;

    D32(0x42cdf0) = 0x1c2;
    D32(0x42cdec) = x;
    sinir = yari + 0x15;
    if (fare < sinir) {
        x = sinir;
        D32(0x42cdec) = x;
    }
    sinir = 0x26a - yari;
    if (x > sinir) {
        x = sinir;
        D32(0x42cdec) = x;
    }
    if (D32(0x434998) == 0 && x != fare) {
        plat_set_cursor(x, D32(0x434978));
        D32(0x434970) = D32(0x42cdec);
    }
    D32(0x431c84) = 0x44;
}

/* 0x4067b0: raketi çizer (yanıp sönen kenar karesi, lazer/yapışkan kipinde üst bindirme) */
void sub_4067b0(void)
{
    int32_t parca, sira, kip, l10, l14;
    int32_t gen, c, sol, ust, sag, alt, h;
    P4Sprite *s;
    DDRect r;
    double f;

    parca = D32(0x431c78) / P4_SPR(D32(0x431c84))->en;
    sira = D32(0x431c64) + parca * 4;
    if (sub_40db80(D32(0x42ca50), 0x40) != 0) {
        D32(0x431c64) = D32(0x431c64) + 1;
        if (D32(0x431c64) > 3) {
            D32(0x431c64) = 0;
        }
        D32(0x42ca50) = sub_40db20();
    }
    kip = D32(0x42ca58);
    if (D32(0x431c6c) == 1) {
        sira += 0x68;
        l14 = 0xf;
        l10 = sira;
    } else if (kip == 1) {
        sira += 0x54;
        l10 = sira;
        l14 = P4_SPR(sira)->boy - 0xe;
    } else {
        sira += 0x40;
        l14 = 0;
        l10 = sira;
    }
    if (kip == 1) {
        uint32_t simdi = plat_ticks_ms();
        if (DU32(0x431c70) < simdi || D32(0x431c18) != D32(0x431c78)) {
            D32(0x42cc08) = sub_40ae20(4) + parca * 4 + 0x7c;
            D32(0x431c70) = (int32_t)(plat_ticks_ms() + 0x21);
            D32(0x431c18) = D32(0x431c78);
        }
        gen = D32(0x431c78);
        if (D32(0x431c6c) == 1) {
            f = (double)D32(0x431c78) * DF64(0x415218);   /* 0.075 */
        } else {
            f = (double)D32(0x431c78) * DF64(0x415220);   /* 0.03 */
        }
        c = crt_ftol(f);
        sol = c - gen / 2 + D32(0x42cdec);
        ust = D32(0x42cdf0) - 0xe;
        s = P4_SPR(D32(0x42cc08));
        h = s->boy;
        r.left = c;
        r.top = 0;
        r.right = gen - c;
        r.bottom = h;
        alt = h + ust;
        sag = gen + sol;
        dds_bltfast((DDSurf *)PSLOT(0x41c728), sol, ust, s->yuzey, &r, 0x11);
        sub_401200(sol, ust, sag, alt);
    }
    sub_401080(l10, D32(0x42cdec) - D32(0x431c78) / 2, D32(0x42cdf0) - l14);
}

/* 0x4069c0: lazer mermilerini yukarı taşır, tuğla/ekran üstü çarpışması */
void sub_4069c0(void)
{
    P4Mermi *m = (P4Mermi *)PSLOT(0x42cddc);
    int32_t r, x, y, sutun, satir;

    PSLOT(0x42cdd8) = m;
    if (m == NULL) {
        return;
    }
    for (;;) {
        m->eskix = m->x;
        m->eskiy = m->y;
        m->y += -8;
        r = sub_40ae20(3);
        D32(0x431c30) = -2;
        D32(0x431c34) = 1 - r;
        x = P4_SPR(0x20)->en / 2 + m->x - 0x14;
        sutun = x / 30;
        y = m->y;
        satir = (y - 0x32) / 15;
        if (y < 0) {
            sub_406cc0();
            m = (P4Mermi *)PSLOT(0x42cdd8);
        } else if (satir >= 0 && satir < 0x14 && D8(0x42ca60 + sutun + satir * 20) != 0) {
            /* ÖZGÜN: sütun sınır denetimi yok */
            if (D32(0x431c90) == 0) {
                sub_406cc0();
            }
            if (sub_405c80(sutun, satir) != 0) {
                D32(0x431cbc) += 4;
            }
            m = (P4Mermi *)PSLOT(0x42cdd8);
        }
        if (m == NULL) {
            break;
        }
        m = m->sonraki;
        PSLOT(0x42cdd8) = m;
        if (m == NULL) {
            PSLOT(0x42cdd8) = PSLOT(0x42cddc);
            break;
        }
    }
}

/* 0x406af0: raketin iki ucundan birer lazer mermisi atar */
void sub_406af0(void)
{
    P4Mermi *m;
    int32_t yari;

    p4_mermi_ekle();
    yari = P4_SPR(0x20)->en / 2;
    m = (P4Mermi *)PSLOT(0x42cdd8);
    m->x = crt_ftol((double)D32(0x431c78) * DF64(0x415228)) - yari + D32(0x42cdec);   /* -0.425 */
    m->y = D32(0x42cdf0) - P4_SPR(0x20)->boy / 2;

    p4_mermi_ekle();
    yari = P4_SPR(0x20)->en / 2;
    m = (P4Mermi *)PSLOT(0x42cdd8);
    m->x = crt_ftol((double)D32(0x431c78) * DF64(0x415230)) - yari + D32(0x42cdec);   /* 0.43 */
    m->y = D32(0x42cdf0) - P4_SPR(0x20)->boy / 2;

    D32(0x42cde8) = D32(0x42cde8) + 2;
    sub_403370(0x11);
    sub_403210(0x11, 0, sub_403550(((P4Mermi *)PSLOT(0x42cdd8))->x), 0);
}

/* 0x406cc0: geçerli mermiyi (0x42cdd8) siler, mermi sayısını azaltır */
void sub_406cc0(void)
{
    P4Mermi *m = (P4Mermi *)PSLOT(0x42cdd8);
    if (m != NULL) {
        if (m->onceki != NULL) {
            m->onceki->sonraki = m->sonraki;
        }
        if (m->sonraki != NULL) {
            m->sonraki->onceki = m->onceki;
            PSLOT(0x42cdd8) = m->sonraki;
        } else {
            PSLOT(0x42cdd8) = m->onceki;
        }
        if (m == (P4Mermi *)PSLOT(0x42cddc)) {
            PSLOT(0x42cddc) = m->sonraki;
        }
        if (m == (P4Mermi *)PSLOT(0x42cde0)) {
            PSLOT(0x42cde0) = m->onceki;
        }
        free(m);
    }
    D32(0x42cde8) = D32(0x42cde8) - 1;
}

/* 0x406d30: (x, y) merkezli kıvılcım animasyonu ekler, ekrana sığdırır */
void sub_406d30(int32_t x, int32_t y)
{
    P4Kivilcim *n = (P4Kivilcim *)malloc(sizeof(P4Kivilcim));
    P4Kivilcim *k;
    if (n == NULL) {
        exit(1);
    }
    n->sonraki = NULL;
    n->onceki = (P4Kivilcim *)PSLOT(0x42cdc0);
    if (PSLOT(0x42cdc0) != NULL) {
        ((P4Kivilcim *)PSLOT(0x42cdc0))->sonraki = n;
        PSLOT(0x42cdc0) = n;
        PSLOT(0x42cdb8) = n;
    } else {
        PSLOT(0x42cdbc) = n;
        PSLOT(0x42cdc0) = n;
        PSLOT(0x42cdb8) = n;
    }
    k = (P4Kivilcim *)PSLOT(0x42cdb8);
    k->x = x - 0x18;
    k->y = y - 0x17;
    k->kare = 0;
    if (k->x < 0) {
        k->x = 0;
    }
    if (k->x + 0x2c > 0x27f) {
        k->x = 0x253;
    }
    if (k->y < 0) {
        k->y = 0;
    }
    if (k->y + 0x2b > 0x1df) {
        k->y = 0x1b4;
    }
}

/* 0x406e10: kıvılcımları çizer ve ilerletir; 22 kareden sonra siler */
void sub_406e10(void)
{
    P4Kivilcim *k = (P4Kivilcim *)PSLOT(0x42cdbc);
    PSLOT(0x42cdb8) = k;
    if (k == NULL) {
        return;
    }
    for (;;) {
        sub_401080(k->kare + 0x91, k->x, k->y);
        k = (P4Kivilcim *)PSLOT(0x42cdb8);
        k->kare = k->kare + 1;
        k = (P4Kivilcim *)PSLOT(0x42cdb8);
        if (k->kare >= 0x16) {
            if (k == NULL) {
                break;
            }
            if (k->onceki != NULL) {
                k->onceki->sonraki = k->sonraki;
            }
            if (k->sonraki != NULL) {
                k->sonraki->onceki = k->onceki;
                PSLOT(0x42cdb8) = k->sonraki;
            } else {
                PSLOT(0x42cdb8) = k->onceki;
            }
            if (k == (P4Kivilcim *)PSLOT(0x42cdbc)) {
                PSLOT(0x42cdbc) = k->sonraki;
            }
            if (k == (P4Kivilcim *)PSLOT(0x42cdc0)) {
                PSLOT(0x42cdc0) = k->onceki;
            }
            free(k);
            k = (P4Kivilcim *)PSLOT(0x42cdb8);
        }
        if (k == NULL) {
            break;
        }
        k = k->sonraki;
        PSLOT(0x42cdb8) = k;
        if (k == NULL) {
            PSLOT(0x42cdb8) = PSLOT(0x42cdbc);
            break;
        }
    }
}

/* 0x406ef0: kırılan tuğladan %20 olasılıkla (ekranda kapsül yoksa) bonus kapsülü düşürür */
void sub_406ef0(int32_t sutun, int32_t satir, int32_t dx, int32_t dy)
{
    int32_t r = sub_40ae20(10);
    int32_t x, y, i, r1, r2, r3, r4;
    P4Kapsul *n, *k;

    if (D32(0x431cb8) >= 1 || r > 1) {
        return;
    }
    x = sutun * 30 + 0x13;
    y = satir * 15 + 0x32;
    sub_403370(2);
    sub_403210(2, 0, sub_403550(x), 0);
    for (i = (D32(0x4349c8) != 0) ? 8 : 0xf; i != 0; i--) {
        r1 = sub_40ae20(7);
        r2 = sub_40ae20(9);
        r3 = sub_40ae20(0xf);
        r4 = sub_40ae20(0x1e);
        sub_407b00(r4 + x, r3 + y, 4 - r2, 2 - r1, 0x10, 1);
    }

    n = (P4Kapsul *)malloc(sizeof(P4Kapsul));
    if (n == NULL) {
        exit(1);
    }
    n->sonraki = NULL;
    n->onceki = (P4Kapsul *)PSLOT(0x431c58);
    if (PSLOT(0x431c58) != NULL) {
        ((P4Kapsul *)PSLOT(0x431c58))->sonraki = n;
        PSLOT(0x431c58) = n;
        PSLOT(0x431c50) = n;
    } else {
        PSLOT(0x431c54) = n;
        PSLOT(0x431c58) = n;
        PSLOT(0x431c50) = n;
    }
    k = (P4Kapsul *)PSLOT(0x431c50);
    k->x = x;
    k->y = y;
    k->dx = dx;
    k->dy = dy;
    k->f18 = 0;

    /* 0x4073d4 atlama tablosu (19 girdi) */
    switch (sub_40ae20(0x13)) {
    case 0:
        if (sub_40ae20(5) == 1) { k->tur = 0; k->kare = 0x23; }
        else { k->tur = 0xd; k->kare = 0x30; }
        break;
    case 1:
        if (sub_40ae20(5) == 1) { k->tur = 1; k->kare = 0x24; }
        else { k->tur = 0xd; k->kare = 0x30; }
        break;
    case 2:  k->tur = 2;   k->kare = 0x25; break;
    case 3:  k->tur = 3;   k->kare = 0x26; break;
    case 4:  k->tur = 4;   k->kare = 0x27; break;
    case 5:  k->tur = 5;   k->kare = 0x28; break;
    case 6:  k->tur = 6;   k->kare = 0x29; break;
    case 7:  k->tur = 7;   k->kare = 0x2a; break;
    case 8:  k->tur = 8;   k->kare = 0x2b; break;
    case 9:  k->tur = 9;   k->kare = 0x2c; break;
    case 10: k->tur = 0xa; k->kare = 0x2d; break;
    case 11: k->tur = 0xb; k->kare = 0x2e; break;
    case 12: k->tur = 0xc; k->kare = 0x2f; break;
    case 13: k->tur = 0xd; k->kare = 0x30; break;
    case 14: k->tur = 0xa; k->kare = 0x2d; break;   /* ÖZGÜN: tür 0xe (kare 0x31) hiç düşmez, yerine 0xa */
    case 15: k->tur = 0xf; k->kare = 0x32; break;
    case 16: k->tur = 0x10; k->kare = 0x33; break;
    case 17: k->tur = 0x11; k->kare = 0x34; break;
    case 18: k->tur = 0x12; k->kare = 0x35; break;
    default: break;
    }
    D32(0x431cb8) = D32(0x431cb8) + 1;
}
