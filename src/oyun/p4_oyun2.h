/* p4: oynanış kodu 2 (0x405c80–0x407420): tuğla vuruşu, animasyon listeleri,
 * raket, lazer mermileri, kıvılcımlar, düşen kapsüller. Yapı düzenleri: cozumleme/notlar_p4.md */
#ifndef DXB_P4_OYUN2_H
#define DXB_P4_OYUN2_H
#include <stdint.h>
#include "plat.h"

/* Sprite tanımı (0x433d18[] gösterici dizisinin girdileri, 40be10'da malloc(0x2d)).
 * Özgün düzen: +0 yüzey*, +4 ?, +8 en, +0xc boy, +0x10 ?, +0x14 RECT kaynak, +0x24 bayt, +0x28 dword.
 * Dizin: 0x433d18 + (D32(0x434968) * 262 + n) * 4. */
typedef struct P4Sprite {
    DDSurf  *yuzey;   /* +0x00 */
    int32_t  f04;     /* +0x04 */
    int32_t  en;      /* +0x08 */
    int32_t  boy;     /* +0x0c */
    int32_t  f10;     /* +0x10 */
    DDRect   kaynak;  /* +0x14 */
    uint8_t  f24;     /* +0x24 */
    int32_t  f28;     /* +0x28 */
} P4Sprite;

/* 0x431c38 (geçerli) / 0x431c3c (baş) / 0x431c40 (son): zincirleme kırılacak tuğla kuyruğu, düğüm 0x14 */
typedef struct P4Zincir {
    int32_t tur;                /* +0x00 (hep 1) */
    int32_t sutun;              /* +0x04 */
    int32_t satir;              /* +0x08 */
    struct P4Zincir *sonraki;   /* +0x0c */
    struct P4Zincir *onceki;    /* +0x10 */
} P4Zincir;

/* 0x42cbf8 / 0x42cbfc / 0x42cc00: tuğla animasyonları, düğüm 0x28 */
typedef struct P4Anim {
    int32_t tur;       /* +0x00: 1 patlayan tuğla (x,y piksel), 2 vurulan tuğla parıltısı (x,y sütun/satır) */
    int32_t kare;      /* +0x04: sprite dizini */
    int32_t x;         /* +0x08 */
    int32_t y;         /* +0x0c */
    uint8_t renk;      /* +0x10: tuğla değeri (tür 2) */
    int32_t sayac;     /* +0x14: kalan kare */
    int32_t gecikme;   /* +0x18 */
    int32_t tik;       /* +0x1c */
    struct P4Anim *sonraki;  /* +0x20 */
    struct P4Anim *onceki;   /* +0x24 */
} P4Anim;

/* 0x42cdb8 / 0x42cdbc / 0x42cdc0: kıvılcım/patlama animasyonu, düğüm 0x14 */
typedef struct P4Kivilcim {
    int32_t x, y;      /* +0x00, +0x04 */
    int32_t kare;      /* +0x08 (0..0x15, sprite 0x91+kare) */
    struct P4Kivilcim *sonraki;  /* +0x0c */
    struct P4Kivilcim *onceki;   /* +0x10 */
} P4Kivilcim;

/* 0x42cdd8 / 0x42cddc / 0x42cde0: lazer mermileri, düğüm 0x18; sayı 0x42cde8 */
typedef struct P4Mermi {
    int32_t x, y;           /* +0x00, +0x04 */
    int32_t eskix, eskiy;   /* +0x08, +0x0c */
    struct P4Mermi *sonraki;  /* +0x10 */
    struct P4Mermi *onceki;   /* +0x14 */
} P4Mermi;

/* 0x431c50 / 0x431c54 / 0x431c58: düşen kapsüller (bonuslar), düğüm 0x24; sayı 0x431cb8 */
typedef struct P4Kapsul {
    int32_t tur;       /* +0x00: bonus türü 0..0x12 */
    int32_t kare;      /* +0x04: sprite 0x23..0x35 */
    int32_t x, y;      /* +0x08, +0x0c (piksel) */
    int32_t dx, dy;    /* +0x10, +0x14 */
    int32_t f18;       /* +0x18 (0) */
    struct P4Kapsul *sonraki;  /* +0x1c */
    struct P4Kapsul *onceki;   /* +0x20 */
} P4Kapsul;

int32_t sub_405c80(int32_t sutun, int32_t satir);
void    sub_406020(void);
void    sub_406070(int32_t sutun, int32_t satir);
void    sub_406140(void);
void    sub_406410(int32_t sutun, int32_t satir);
void    sub_4064b0(int32_t sutun, int32_t satir, int32_t renk, int32_t kip);
void    sub_4065e0(void);
void    sub_406730(void);
void    sub_4067b0(void);
void    sub_4069c0(void);
void    sub_406af0(void);
void    sub_406cc0(void);
void    sub_406d30(int32_t x, int32_t y);
void    sub_406e10(void);
void    sub_406ef0(int32_t sutun, int32_t satir, int32_t dx, int32_t dy);

#endif
