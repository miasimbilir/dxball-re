/* p3: oynanışın çekirdeği (0x4044d0-0x405c80) */
#include "oyun.h"

/* Başka parçaların işlevleri: yalnız dönüş türü int olmayanlar bildirildi,
 * diğerleri örtük (C4013). Varsayılan imzalar notlar_p3.md'de. */
double sub_40d7b0(int32_t aci);   /* cos(derece) tablodan */
double sub_40d770(int32_t aci);   /* sin(derece) tablodan */

/* Sprite tanımı: p4_oyun2.h'deki P4Sprite (0x433d18[] girdileri; +8 en, +0xc boy).
 * Dizin: 0x433d18 + (takım * 262 + no) * 4, takım = D32(0x434968). */
#define P3_SPR(no) ((P4Sprite *)PSLOT(0x433d18 + (D32(0x434968) * 262 + (no)) * 4))
#define P3_SPR_W(no) (P3_SPR(no)->en)
#define P3_SPR_H(no) (P3_SPR(no)->boy)

#define P3_TOP (*(DXTop **)&PSLOT(0x431c20))   /* geçerli top */
#define P3_BAS (*(DXTop **)&PSLOT(0x431c24))   /* ilk top */
#define P3_SON (*(DXTop **)&PSLOT(0x431c28))   /* son top */

/* Mermi listesi (42cddc baş, 42cde0 son, 42cdd8 gezici): P4Mermi.
 * Tuğla zincir kuyruğu (431c3c baş, 431c40 son, 431c38 gezici): P4Zincir. */

/* cdq / xor / sub: işaretli mutlak değer (INT_MIN kendisi kalır) */
int32_t p3_abs(int32_t v)
{
    uint32_t m = (uint32_t)(v >> 31);
    return (int32_t)(((uint32_t)v ^ m) - m);
}

/* Topun sesi: durdur + topun x'ine göre pan ile çal */
void p3_top_sesi(int32_t ses)
{
    sub_403370(ses);
    sub_403210(ses, 0, sub_403550(P3_TOP->x), 0);
}

/* 0x4044d0: oyun karesi: duraklama, nesne güncellemeleri, çizim, bonus bayrakları, fare tıkları */
void sub_4044d0(void)
{
    int cont;

    if (D32(0x431c74) == 1) {   /* duraklatıldı: yalnız yanıp sönen yazı */
        if (sub_40db80(D32(0x431cac), 0x20) != 0) {
            sub_402af0(0xe0, 0xe7, 1);
            D32(0x431cac) = sub_40db20();
        }
        return;
    }

    D32(0x42ca58) = 0;
    sub_408740();
    sub_406730();
    sub_404e80();
    sub_4069c0();
    sub_407420();
    sub_407bf0();
    if (D32(0x417a04) != 0)
        sub_402240(1);

    {
        static uint64_t s_tick_start = 0;
        uint64_t freq = plat_perf_freq();
        uint64_t tick_len = freq / 60;
        uint64_t now = plat_perf_counter();
        if (s_tick_start == 0 || now > s_tick_start + tick_len * 4)
            s_tick_start = now;
        uint64_t next_tick = s_tick_start + tick_len;

        int32_t prev_rx = D32(0x431c60);
        int32_t curr_rx = D32(0x42cdec);
        D32(0x431c60) = curr_rx;
        D32(0x431c68) = D32(0x42cdf0);

        /* İlk alt-karede statik parçacıkları/kıvılcımları bir kez ilerlet */
        int first_sub = 1;
        int unlocked = plat_fps_unlocked();
        for (;;) {
            now = plat_perf_counter();
            double alpha = (unlocked && tick_len > 0 && now < next_tick)
                ? (double)(now - s_tick_start) / (double)tick_len
                : 1.0;
            if (alpha < 0.0) alpha = 0.0;
            if (alpha > 1.0) alpha = 1.0;

            sub_401430();
            if (first_sub) {
                sub_406020();
            }

            /* mermileri enterpole ederek çiz (sprite 0x20) */
            PSLOT(0x42cdd8) = PSLOT(0x42cddc);
            if (PSLOT(0x42cddc) != NULL) {
                do {
                    P4Mermi *m = (P4Mermi *)PSLOT(0x42cdd8);
                    int32_t mx = m->eskix + (int32_t)((m->x - m->eskix) * alpha);
                    int32_t my = m->eskiy + (int32_t)((m->y - m->eskiy) * alpha);
                    sub_401080(0x20, mx, my);
                    cont = 0;
                    m = (P4Mermi *)PSLOT(0x42cdd8);
                    if (m != NULL) {
                        PSLOT(0x42cdd8) = m->sonraki;
                        if (m->sonraki != NULL)
                            cont = 1;
                        else
                            PSLOT(0x42cdd8) = PSLOT(0x42cddc);
                    }
                } while (cont);
            }

            if (first_sub) {
                sub_406e10();
            }

            /* raketi enterpole ederek çiz */
            D32(0x42cdec) = prev_rx + (int32_t)((curr_rx - prev_rx) * alpha);
            sub_4067b0();
            D32(0x42cdec) = curr_rx;

            /* topları enterpole ederek çiz */
            P3_TOP = P3_BAS;
            if (P3_BAS != NULL) {
                do {
                    DXTop *t = P3_TOP;
                    int32_t tx = t->eski_x + (int32_t)((t->x - t->eski_x) * alpha);
                    int32_t ty = t->eski_y + (int32_t)((t->y - t->eski_y) * alpha);
                    sub_401080(t->sprite, tx, ty);
                    cont = 0;
                    t = P3_TOP;
                    if (t != NULL) {
                        P3_TOP = t->next;
                        if (t->next != NULL)
                            cont = 1;
                        else
                            P3_TOP = P3_BAS;
                    }
                } while (cont);
            }

            /* düşen kapsülleri (bonusları) her alt-karede enterpole ederek çiz */
            {
                P4Kapsul *k = (P4Kapsul *)PSLOT(0x431c54);
                while (k != NULL) {
                    int32_t kx = (k->x - k->dx) + (int32_t)(k->dx * alpha);
                    int32_t ky = (k->y - k->dy) + (int32_t)(k->dy * alpha);
                    sub_401140(k->kare, kx, ky);
                    k = k->sonraki;
                }
            }

            if (first_sub) {
                sub_407db0();
                if (D32(0x431c48) == 1) {
                    sub_408c20();
                } else if (D32(0x431c48) > 1) {
                    if (D32(0x42cdd4) != 0) {
                        D32(0x42cdd4) = 0;
                        sub_403370(0x15);
                    }
                }
                sub_408ed0();
                first_sub = 0;
            }

            if (D32(0x417a04) == 0) {
                if (D32(0x4349c8) == 0) {
                    dx_flip();
                    D32(0x42c13c) = 1 - D32(0x42c13c);
                    if (D32(0x4349c0) == 0)
                        sub_402240(1);
                } else {
                    sub_402240(1);
                    sub_401700();
                }
            }

            if (alpha >= 1.0)
                break;
        }
        s_tick_start = next_tick;
    }
    if (sub_40db80(D32(0x431cac), 0x14) != 0) {
        sub_402af0(0xe0, 0xe7, 1);
        D32(0x431cac) = sub_40db20();
    }

    /* tuğla olay listesi: her öğe işlenip silinir */
    PSLOT(0x431c38) = PSLOT(0x431c3c);
    if (PSLOT(0x431c3c) != NULL) {
        do {
            P4Zincir *o = (P4Zincir *)PSLOT(0x431c38);
            if (o->tur == 1 && D8(0x42cc10 + o->sutun + o->satir * 20) == 0) {
                int32_t r;
                sub_406070(o->sutun, o->satir);
                D32(0x431cbc) += 4;
                r = sub_40ae20(5);
                o = (P4Zincir *)PSLOT(0x431c38);
                sub_406ef0(o->sutun, o->satir, r - 2, -2);
                o = (P4Zincir *)PSLOT(0x431c38);
            }
            cont = 0;
            if (o != NULL) {
                if (o->onceki != NULL)
                    o->onceki->sonraki = o->sonraki;
                if (o->sonraki != NULL) {
                    o->sonraki->onceki = o->onceki;
                    PSLOT(0x431c38) = o->sonraki;
                } else {
                    PSLOT(0x431c38) = o->onceki;
                }
                if (o == (P4Zincir *)PSLOT(0x431c3c))
                    PSLOT(0x431c3c) = o->sonraki;
                if (o == (P4Zincir *)PSLOT(0x431c40))
                    PSLOT(0x431c40) = o->onceki;
                free(o);
                /* ÖZGÜN HATA: silmeden sonra gezici zaten sonrakine geçmişken bir
                 * kez daha ilerletiliyor; arka arkaya iki öğeden biri atlanır. */
                o = (P4Zincir *)PSLOT(0x431c38);
                if (o != NULL) {
                    PSLOT(0x431c38) = o->sonraki;
                    if (o->sonraki != NULL)
                        cont = 1;
                    else
                        PSLOT(0x431c38) = PSLOT(0x431c3c);
                }
            }
        } while (cont);
    }

    if (D32(0x431cc4) == 1) {
        int32_t ses = sub_40ae20(3) + 0x1e;
        sub_403370(ses);
        sub_403210(ses, 0, 0, 0);
        D32(0x431cc4) = 0;
    }

    /* yavaşlatma bonusu: tüm toplar hız 4 */
    if (D32(0x42ca20) == 1) {
        P3_TOP = P3_BAS;
        if (P3_BAS != NULL) {
            do {
                DXTop *t = P3_TOP;
                int32_t sx = (t->vx <= 0) ? -1 : 1;
                int32_t sy = (t->vy <= 0) ? -1 : 1;
                t->hiz = 4;
                t = P3_TOP;
                t->vx = crt_ftol(sub_40d7b0(t->aci) * (double)t->hiz * DF64(0x4151b0) /* 1.2 */);
                t = P3_TOP;
                t->vy = crt_ftol(-(sub_40d770(t->aci) * (double)t->hiz));
                t = P3_TOP;
                t->vx = (int32_t)((uint32_t)p3_abs(t->vx) * (uint32_t)sx);
                t->vy = (int32_t)((uint32_t)p3_abs(t->vy) * (uint32_t)sy);
                if (t->sprite != 0x3d)
                    t->sprite = 1;
                cont = 0;
                t = P3_TOP;
                if (t != NULL) {
                    P3_TOP = t->next;
                    if (t->next != NULL)
                        cont = 1;
                    else
                        P3_TOP = P3_BAS;
                }
            } while (cont);
        }
        D32(0x42ca20) = 0;
    }

    /* hızlandırma bonusu: tüm toplar hız+2 (en çok 9) */
    if (D32(0x431c4c) == 1) {
        P3_TOP = P3_BAS;
        if (P3_BAS != NULL) {
            do {
                DXTop *t = P3_TOP;
                int32_t sx = (t->vx <= 0) ? -1 : 1;
                int32_t sy = (t->vy <= 0) ? -1 : 1;
                t->hiz += 2;
                t = P3_TOP;
                if (t->hiz > 9)
                    t->hiz = 9;
                t = P3_TOP;
                t->vx = crt_ftol(sub_40d7b0(t->aci) * (double)t->hiz * DF64(0x4151b0) /* 1.2 */);
                t = P3_TOP;
                t->vy = crt_ftol(-(sub_40d770(t->aci) * (double)t->hiz));
                t = P3_TOP;
                t->vx = (int32_t)((uint32_t)p3_abs(t->vx) * (uint32_t)sx);
                t->vy = (int32_t)((uint32_t)p3_abs(t->vy) * (uint32_t)sy);
                cont = 0;
                t = P3_TOP;
                if (t != NULL) {
                    P3_TOP = t->next;
                    if (t->next != NULL)
                        cont = 1;
                    else
                        P3_TOP = P3_BAS;
                }
            } while (cont);
        }
        D32(0x431c4c) = 0;
    }

    /* tüm toplar sprite 0x37 */
    if (D32(0x42cdcc) == 1) {
        P3_TOP = P3_BAS;
        if (P3_BAS != NULL) {
            do {
                DXTop *t = P3_TOP;
                t->sprite = 0x37;
                cont = 0;
                t = P3_TOP;
                if (t != NULL) {
                    P3_TOP = t->next;
                    if (t->next != NULL)
                        cont = 1;
                    else
                        P3_TOP = P3_BAS;
                }
            } while (cont);
        }
        D32(0x42cdcc) = 0;
    }

    if (D32(0x431c80) == 1) {
        sub_407eb0();
        D32(0x431c80) = 0;
    }
    if (D32(0x431cb4) == 1) {
        sub_408580();
        D32(0x431cb4) = 0;
    }
    if (D32(0x431c48) <= 0) {
        PSLOT(0x42cbf8) = PSLOT(0x42cbfc);
        if (PSLOT(0x42cbfc) == NULL) {
            PSLOT(0x42cdb8) = PSLOT(0x42cdbc);
            if (PSLOT(0x42cdbc) == NULL)
                sub_408930();
        }
    }
    sub_408b40();

    {
        int32_t tik = D32(0x434990);
        if (tik == 1) {            /* sol tık */
            D32(0x431c88) = 1;
            if (D32(0x431c6c) == 1 && D32(0x42cde8) < 6)
                sub_406af0();
            tik = 0;
            D32(0x434990) = 0;
        } else {
            D32(0x431c88) = 0;
        }
        if (tik == 2)              /* sağ tık */
            D32(0x434990) = 0;
    }
}

/* 0x404ad0: oyun içi tuş: P duraklat, Ctrl+F1..F4 hileler, F5 rastgele müzik, F6 müziği kes, F12 pan ters */
void sub_404ad0(int32_t tus)
{
    int32_t durak = D32(0x431c74);
    uint32_t k;

    if (durak == 1) {
        D32(0x431c74) = 0;
        if (D32(0x42ca5c) == 0) {
            sub_402770(1, 0xa, 0, 0xff, 0);
            sub_40aad0();
            sub_402770(1, 0xa, 0, 0xff, 1);
            return;
        }
        goto devam;
    }

    k = (uint32_t)((int32_t)(int8_t)tus - 0x20);
    if (k > 0x5b)
        return;
    switch ((int32_t)k + 0x20) {
    case 0x50:   /* 'P' */
        if (durak != 0)
            return;
        D32(0x431c74) = 1;
        if (D32(0x42ca5c) == 0)
            sub_402770(1, 0xa, 0, 0xff, 0);
        goto devam;
    case VK_F1:
        if (D32(0x434994) == 0)
            return;
        D32(0x431c8c) = 0;
        D32(0x431c6c) = 0;
        D32(0x431c78) = P3_SPR_W(68);
        return;
    case VK_F1 + 1:
        if (D32(0x434994) == 0)
            return;
        D32(0x431c8c) = 1;
        return;
    case VK_F1 + 2:
        if (D32(0x434994) == 0)
            return;
        D32(0x431c6c) = 1;
        return;
    case VK_F1 + 3:
        if (D32(0x434994) == 0)
            return;
        D32(0x431c78) = (int32_t)((uint32_t)P3_SPR_W(68) << 1);
        return;
    case VK_F1 + 4: {
        int32_t r = sub_40ae20(6);
        sub_402200();
        switch ((uint32_t)r) {
        case 0: sub_402100((const char *)DPTR(0x416654), 1); break;
        case 1: sub_402100((const char *)DPTR(0x416644), 1); break;
        case 2: sub_402100((const char *)DPTR(0x416638), 1); break;
        case 3: sub_402100((const char *)DPTR(0x416628), 1); break;
        case 4: sub_402100((const char *)DPTR(0x41661c), 1); break;
        case 5: sub_402100((const char *)DPTR(0x41660c), 1); break;
        default: break;
        }
        return;
    }
    case VK_F1 + 5:
        sub_402200();
        return;
    case VK_F12:
        DF64(0x416068) = DF64(0x416068) * DF64(0x4151b8);   /* * -1.0: stereo ters */
        return;
    default:
        return;
    }

devam:
    sub_40aad0();
    sub_402770(1, 0xa, 0, 0xff, 1);
}

/* 0x404d70: yeni top ekler (raketin üstünde), geçerli top yapar */
void sub_404d70(void)
{
    DXTop *t;

    D32(0x42cbf0) += 1;
    t = (DXTop *)malloc(sizeof(DXTop));   /* özgünde new(0x3c) */
    if (t != NULL) {
        t->next = NULL;
        t->prev = P3_SON;
        if (P3_SON != NULL) {
            P3_SON->next = t;
            P3_SON = t;
            P3_TOP = t;
        } else {
            P3_BAS = t;
            P3_SON = t;
            P3_TOP = t;
        }
    } else {
        exit(1);
    }
    t = P3_TOP;
    t->sprite = 1;
    t->x = D32(0x42cdec) + 1;
    t->y = D32(0x42cdf0) - P3_SPR_H(t->sprite);
    t->eski_x = t->x;
    t->eski_y = t->y;
    t->vx = 0;
    t->vy = 0;
    t->aci = 0;
    t->hiz = 5;
    t->sekme = 0;
    t->yapisik = 0;
    t->ofs = 0;
    t->bos_sekme = 0;
    sub_405710();
}

/* 0x404e80: tüm topları ilerletir: duvar/raket/tuğla çarpışması, yapışık top, düşen top */
void sub_404e80(void)
{
    int cont;

    P3_TOP = P3_BAS;
    if (P3_BAS == NULL) {
        sub_408990();   /* top kalmadı */
        return;
    }

    do {
        DXTop *t = P3_TOP;

        if (t->yapisik != 0) {
            /* rakete yapışık top */
            if (D32(0x431c88) == 1) {
                t->yapisik = 0;
                sub_405710();
                t = P3_TOP;
            }
            D32(0x42ca58) = 1;
            t->eski_x = t->x;
            t = P3_TOP;
            t->eski_y = t->y;
            t = P3_TOP;
            t->x = t->ofs + D32(0x42cdec);
            t = P3_TOP;
            t->y = D32(0x42cdf0) - P3_SPR_H(t->sprite);
            goto sonraki;
        }

        t->eski_x = t->x;
        t = P3_TOP;
        t->eski_y = t->y;
        t = P3_TOP;
        t->x = t->x + t->vx;
        t = P3_TOP;
        t->y = t->y + t->vy;
        if (D32(0x42ca38) != 0)
            P3_TOP->y++;

        t = P3_TOP;
        if (t->sprite == 0x3d) {   /* ateş topu kıvılcımı */
            int32_t n = (D32(0x4349c8) != 0) ? 0xe - t->hiz : 0xb - t->hiz;
            if (sub_40ae20(n) == 0) {
                int32_t yv = P3_TOP->vy / 2;
                int32_t xv = P3_TOP->vx / 2;
                int32_t ry = sub_40ae20(P3_SPR_H(61)) + P3_TOP->y;
                int32_t rx = sub_40ae20(P3_SPR_W(61)) + P3_TOP->x;
                sub_407b00(rx, ry, xv, yv, 0x5f, 0);
            }
            t = P3_TOP;
        }

        /* alt kenar: top düştü */
        if (t->y > 0x1df - P3_SPR_H(t->sprite)) {
            sub_403370(5);
            sub_403210(5, 0, sub_403550(P3_TOP->x), 0);
            sub_405a00();
            goto sonraki;
        }
        /* sol duvar */
        if (t->x < 0x14) {
            t->x = 0x14;
            t = P3_TOP;
            t->vx = p3_abs(t->vx);
            p3_top_sesi(4);
            P3_TOP->sekme++;
            P3_TOP->bos_sekme++;
            t = P3_TOP;
        }
        /* sağ duvar */
        {
            int32_t sinir = 0x26b - P3_SPR_W(t->sprite);
            if (t->x > sinir) {
                t->x = sinir;
                t = P3_TOP;
                t->vx = (int32_t)(0u - (uint32_t)p3_abs(t->vx));
                p3_top_sesi(4);
                P3_TOP->sekme++;
                P3_TOP->bos_sekme++;
                t = P3_TOP;
            }
        }
        /* tavan */
        if (t->y < 0) {
            t->y = 0;
            t = P3_TOP;
            t->vy = p3_abs(t->vy);
            p3_top_sesi(4);
            P3_TOP->sekme++;
            P3_TOP->bos_sekme++;
            t = P3_TOP;
        }

        /* raket */
        {
            int32_t ty = t->y, tx = t->x;
            int32_t yarim = D32(0x431c78) / 2;
            P4Sprite *s = P3_SPR(t->sprite);
            int32_t px = D32(0x431c60), py = D32(0x431c68);
            if (sub_40d5e0(px - yarim, py, px + yarim, py + 7,
                           tx, ty, s->en + tx, s->boy + ty) == 0)
                goto tuglalar;
        }
        t = P3_TOP;
        if (t->vy <= 0)
            goto tuglalar;
        t->bos_sekme = 0;
        t = P3_TOP;
        if (t->sekme > 0x28) {
            t->hiz++;
            t = P3_TOP;
            if (t->hiz > 9)
                t->hiz = 9;
            t = P3_TOP;
            t->sekme = 0;
        }
        if (D32(0x42cdd0) == 1)
            sub_4085d0();
        if (D32(0x431c8c) == 1) {
            /* yakalama: top rakete yapışır */
            int32_t isaret, sinir;
            p3_top_sesi(0x12);
            P3_TOP->yapisik = 1;
            t = P3_TOP;
            t->ofs = t->x - D32(0x42cdec);
            t = P3_TOP;
            isaret = (t->ofs <= 0) ? -1 : 1;
            sinir = crt_ftol((double)D32(0x431c78) * DF64(0x4151c0) /* 0.4 */);
            if (p3_abs(t->ofs) > sinir) {
                t->ofs = isaret * sinir;
                t = P3_TOP;
                t->ofs = t->ofs + -(P3_SPR_W(t->sprite) / 2);
            }
            goto tuglalar;
        }
        p3_top_sesi(0);
        sub_405710();
        if (P3_TOP->hiz > 7) {
            int32_t n;
            sub_403210(0xf, 0, sub_403550(P3_TOP->x), 0);
            n = (D32(0x4349c8) != 0) ? 6 : 10;
            do {
                int32_t r1 = sub_40ae20(3);
                int32_t r2 = sub_40ae20(7);
                sub_407b00(P3_TOP->x, P3_TOP->y, 3 - r2, -1 - r1, 0xb0, 1);
            } while (--n != 0);
        }

    tuglalar:
        t = P3_TOP;
        D32(0x431c34) = t->vx;
        D32(0x431c30) = t->vy / 2;

        /* dikey: yukarı gidiyorsa üst orta, aşağı gidiyorsa alt orta nokta */
        if (t->vy < 0) {
            int32_t ty = t->y;
            if (sub_405910(P3_SPR_W(t->sprite) / 2 + t->x, ty) == 0)
                goto yatay;
            if (D32(0x431c90) == 0) {
                t = P3_TOP;
                t->vy = p3_abs(t->vy);
                P3_TOP->y += 0xf - (ty - 0x32) % 0xf;
            }
        } else {
            int32_t ty = t->y + P3_SPR_H(t->sprite);
            if (sub_405910(P3_SPR_W(t->sprite) / 2 + t->x, ty) == 0)
                goto yatay;
            if (D32(0x431c90) == 0) {
                t = P3_TOP;
                t->vy = (int32_t)(0u - (uint32_t)p3_abs(t->vy));
                P3_TOP->y -= (ty - 0x32) % 0xf;
            }
        }
        P3_TOP->sekme++;
        P3_TOP->bos_sekme++;

    yatay:
        t = P3_TOP;
        if (t->vx < 0) {
            int32_t yy = t->y - crt_ftol((double)P3_SPR_H(t->sprite) * DF64(0x4151c8) /* -0.15 */);
            if (sub_405910(t->x - 2, yy) == 0) {
                t = P3_TOP;
                yy = t->y - crt_ftol((double)P3_SPR_H(t->sprite) * DF64(0x4151d0) /* -0.85 */);
                if (sub_405910(t->x - 2, yy) == 0)
                    goto sayac;
            }
            if (D32(0x431c90) == 0) {
                t = P3_TOP;
                t->vx = p3_abs(t->vx);
            }
        } else {
            int32_t xx = P3_SPR_W(t->sprite) + t->x + 2;
            int32_t yy = t->y - crt_ftol((double)P3_SPR_H(t->sprite) * DF64(0x4151c8) /* -0.15 */);
            if (sub_405910(xx, yy) == 0) {
                t = P3_TOP;
                xx = P3_SPR_W(t->sprite) + t->x + 2;
                yy = t->y - crt_ftol((double)P3_SPR_H(t->sprite) * DF64(0x4151d0) /* -0.85 */);
                if (sub_405910(xx, yy) == 0)
                    goto sayac;
            }
            if (D32(0x431c90) == 0) {
                t = P3_TOP;
                t->vx = (int32_t)(0u - (uint32_t)p3_abs(t->vx));
            }
        }
        P3_TOP->sekme++;
        P3_TOP->bos_sekme++;

    sayac:
        if (P3_TOP->bos_sekme > 0x12c) {
            sub_4084b0();
            P3_TOP->bos_sekme = 0;
        }

    sonraki:
        /* ÖZGÜN HATA: 405a00 topu silince gezici sonrakine geçer, burada bir kez
         * daha ilerletilir; silinen topun ardındaki top o karede atlanır. */
        cont = 0;
        t = P3_TOP;
        if (t != NULL) {
            P3_TOP = t->next;
            if (t->next != NULL)
                cont = 1;
            else
                P3_TOP = P3_BAS;
        }
    } while (cont);
}

/* 0x405710: topun rakete değdiği noktaya göre açıyı (30..150) ve hızı yeniden hesaplar */
void sub_405710(void)
{
    DXTop *t = P3_TOP;
    int32_t orta = P3_SPR_W(t->sprite) / 2 + t->x;
    int32_t gen = D32(0x431c78);
    float f = (float)(((double)orta - ((double)D32(0x42cdec) - (double)(gen / 2))) / (double)D32(0x431c78));

    if (!((double)f > DF64(0x4151d8))) {          /* 0.07 */
        t->aci = 0x96;
        sub_403370(0x10);
        sub_403210(0x10, 0, sub_403550(P3_TOP->x), 0);
    } else if (!((double)f > DF64(0x4151e0))) {   /* 0.2 */
        t->aci = 0x87;
    } else if (!((double)f > DF64(0x4151e8))) {   /* 0.35 */
        t->aci = 0x78;
    } else if (!((double)f > DF64(0x4151f0))) {   /* 0.5 */
        t->aci = 0x69;
    } else if (!((double)f > DF64(0x4151f8))) {   /* 0.65 */
        t->aci = 0x4b;
    } else if (!((double)f > DF64(0x415200))) {   /* 0.8 */
        t->aci = 0x3c;
    } else if (!((double)f > DF64(0x415208))) {   /* 0.93 */
        t->aci = 0x2d;
    } else {
        t->aci = 0x1e;
        sub_403370(0x10);
        sub_403210(0x10, 0, sub_403550(P3_TOP->x), 0);
    }

    t = P3_TOP;
    if (t->aci > 0x1e && t->aci < 0x96)
        t->y = D32(0x42cdf0) - P3_SPR_H(t->sprite);

    t = P3_TOP;
    t->vx = crt_ftol(sub_40d7b0(t->aci) * (double)t->hiz * DF64(0x415210) /* 1.2 */);
    t = P3_TOP;
    t->vy = crt_ftol(-(sub_40d770(t->aci) * (double)t->hiz));
}

/* 0x405910: (x,y) noktasındaki tuğlaya vurur; tuğla varsa 1 döner */
int32_t sub_405910(int32_t x, int32_t y)
{
    int32_t sutun, satir;
    uint32_t adr;
    uint8_t tugla;

    if (y < 0x32 || y > 0x15d)
        return 0;
    sutun = (x - 0x14) / 30;
    satir = (y - 0x32) / 15;
    if (sutun < 0)
        sutun = 0;
    if (sutun > 0x13)
        sutun = 0x13;
    if (satir < 0)
        satir = 0;
    if (satir > 0x13)
        satir = 0x13;

    adr = 0x42ca60 + sutun + satir * 20;
    tugla = D8(adr);
    if (tugla == 0)
        return 0;

    if (P3_TOP->sprite == 0x3d) {   /* ateş topu: tuğla patlar */
        if (tugla == 2)
            D32(0x431c48)++;
        D8(adr) = 8;
        if (D32(0x431c90) == 0)
            sub_406d30(x, y);
    }
    if (sub_405c80(sutun, satir) != 0)
        D32(0x431cbc) = D32(0x431cbc) + P3_TOP->hiz * 2;
    return 1;
}

/* 0x405a00: geçerli topu listeden çıkarır ve siler; top sayısını azaltır */
void sub_405a00(void)
{
    DXTop *t;

    if (D32(0x42cbf0) <= 0)
        return;
    t = P3_TOP;
    if (t != NULL) {
        if (t->prev != NULL)
            t->prev->next = t->next;
        if (t->next != NULL) {
            t->next->prev = t->prev;
            P3_TOP = t->next;
        } else {
            P3_TOP = t->prev;
        }
        if (t == P3_BAS)
            P3_BAS = t->next;
        if (t == P3_SON)
            P3_SON = t->prev;
        free(t);
    }
    D32(0x42cbf0)--;
}

/* 0x405a70: tuğla durum dizisini (42cc10, 400 bayt) sıfırlar, bölümü kurar */
void sub_405a70(void)
{
    memset(DPTR(0x42cc10), 0, 400);
    sub_403ed0(D32(0x42ca54));
}

/* 0x405a90: tüm tuğla alanını 4349b4 yüzeyine yeniden çizer */
void sub_405a90(int32_t yalniz_yuzey)
{
    int32_t sutun, satir;

    sub_40bd60(PSLOT(0x4349b4));
    for (sutun = 0; sutun < 0x14; sutun++)
        for (satir = 0; satir < 0x14; satir++)
            sub_405ad0(sutun, satir, yalniz_yuzey);
}

/* 0x405ad0: bir tuğlayı türüne göre çizer (0: arka plandan sil); 3. değişken 0 ise kirli dikdörtgen ekler */
void sub_405ad0(int32_t sutun, int32_t satir, int32_t yalniz_yuzey)
{
    DDRect r;
    int32_t tur;

    r.left = sutun * 30 + 0x14;
    r.right = sutun * 30 + 0x32;
    r.top = satir * 15 + 0x32;
    r.bottom = satir * 15 + 0x41;
    tur = DS8(0x42ca60 + sutun + satir * 20);

    switch (tur) {
    case 0:
    sil:
        dds_bltfast((DDSurf *)PSLOT(0x434960), r.left, r.top,
                    (DDSurf *)PSLOT(0x431fcc), &r, DDBLTFAST_WAIT);
        break;
    case 1: sub_40bdd0(3, r.left, r.top); break;
    case 2: sub_40bdd0(4, r.left, r.top); break;
    case 3: sub_40bdd0(5, r.left, r.top); break;
    case 4: sub_40bdd0(6, r.left, r.top); break;
    case 5: sub_40bdd0(7, r.left, r.top); break;
    case 6: sub_40bdd0(8, r.left, r.top); break;
    case 7:
        if (D32(0x431fd0) == 1)
            goto sil;
        sub_40bdd0(0x13, r.left, r.top);
        break;
    case 8: sub_40bdd0(9, r.left, r.top); break;
    case 9: sub_40bdd0(0xa, r.left, r.top); break;
    case 10: sub_40bdd0(0xb, r.left, r.top); break;
    case 11: sub_40bdd0(0xc, r.left, r.top); break;
    case 12: sub_40bdd0(0xd, r.left, r.top); break;
    case 13: sub_40bdd0(0xe, r.left, r.top); break;
    case 14: sub_40bdd0(0xf, r.left, r.top); break;
    case 15: sub_40bdd0(0x10, r.left, r.top); break;
    case 16: sub_40bdd0(0x11, r.left, r.top); break;
    case 17: sub_40bdd0(0x12, r.left, r.top); break;
    case 18: sub_40bdd0(0x38, r.left, r.top); break;
    case 19: sub_40bdd0(0x39, r.left, r.top); break;
    case 20: sub_40bdd0(0x3a, r.left, r.top); break;
    case 21: sub_40bdd0(0x3b, r.left, r.top); break;
    case 22: sub_40bdd0(0x3c, r.left, r.top); break;
    default: break;   /* negatif ya da 22'den büyük: çizilmez */
    }

    if (yalniz_yuzey == 0)
        sub_401350(r.left, r.top, r.right, r.bottom);
}
