/* p5: oyun kodu 3 (0x407420-0x409410): kapsüller, parçacıklar, top çoğaltma,
 * tuğla ızgarası etkileri, skor/can çizimi, bölüm başlatma, saatli bomba, liste temizliği. */
#ifndef DXB_P5_OYUN3_H
#define DXB_P5_OYUN3_H
#include <stdint.h>

/*
 * malloc'lu bağlı liste düğümleri. Tam sayı alanlar özgün sırasıyla int32_t,
 * sonraki/önceki göstericileri gerçek C göstericisi (32 bitte özgün düzenle aynı).
 * Liste başlıkları görüntüde üç gösterici yuvası: [geçerli, baş, son].
 */

/* 0x24 bayt; liste 431c50 (geçerli) / 431c54 (baş) / 431c58 (son): düşen kapsüller */
typedef struct P5_Kapsul {
    int32_t tur;      /* +0x00 etki türü 0..0x12 (sub_407420 switch) */
    int32_t sprite;   /* +0x04 sprite dizini 0x23..0x35 */
    int32_t x;        /* +0x08 */
    int32_t y;        /* +0x0c */
    int32_t dx;       /* +0x10 */
    int32_t dy;       /* +0x14 */
    int32_t sayac;    /* +0x18 yerçekimi sayacı (20'yi geçince dy++) */
    struct P5_Kapsul *sonraki;  /* +0x1c */
    struct P5_Kapsul *onceki;   /* +0x20 */
} P5_Kapsul;

/* 0x2c bayt; liste 42ca28 / 42ca2c / 42ca30: 2x2 piksellik parçacıklar */
typedef struct P5_Parcacik {
    int32_t x, y;         /* +0x00 +0x04 */
    int32_t dx, dy;       /* +0x08 +0x0c */
    int32_t yercekimi;    /* +0x10 1 ise her 6 karede dy++ */
    int32_t yc_sayac;     /* +0x14 */
    int32_t renk;         /* +0x18 palet dizini, her 5 karede +1 */
    int32_t yas;          /* +0x1c 6'yı geçince silinir */
    int32_t yas_sayac;    /* +0x20 */
    struct P5_Parcacik *sonraki;  /* +0x24 */
    struct P5_Parcacik *onceki;   /* +0x28 */
} P5_Parcacik;

/* 0x3c bayt; top listesi 431c20 / 431c24 / 431c28 (ve geçici kopya listesi 431c98 / 431c9c / 431ca0) */
typedef struct P5_Top {
    int32_t x, y;         /* +0x00 +0x04 */
    int32_t a08, a0c;     /* +0x08 +0x0c (404d70: x,y kopyası; önceki konum?) */
    int32_t dx, dy;       /* +0x10 +0x14 */
    int32_t sprite;       /* +0x18 (1 normal, 0x3d ateş topu) */
    int32_t a1c;          /* +0x1c */
    int32_t a20;          /* +0x20 (404d70: 5; hız?) */
    int32_t a24;          /* +0x24 */
    int32_t yapisik;      /* +0x28 1: rakete yapışık */
    int32_t a2c, a30;     /* +0x2c +0x30 */
    struct P5_Top *sonraki;  /* +0x34 */
    struct P5_Top *onceki;   /* +0x38 */
} P5_Top;

/* 0x14 bayt; liste 42ca40 / 42ca44 / 42ca48: patlayıcı tuğla yayılımı (sub_408260) */
typedef struct P5_Hucre {
    int32_t a00;          /* +0x00 kullanılmıyor */
    int32_t sx, sy;       /* +0x04 sütun, +0x08 satır */
    struct P5_Hucre *sonraki;  /* +0x0c */
    struct P5_Hucre *onceki;   /* +0x10 */
} P5_Hucre;

void    sub_407420(void);
void    sub_407a40(void);
void    sub_407a90(void);
void    sub_407b00(int32_t x, int32_t y, int32_t dx, int32_t dy, int32_t renk, int32_t yercekimi);
void    sub_407bf0(void);
void    sub_407db0(void);
void    sub_407eb0(void);
void    sub_408260(void);
void    sub_4084b0(void);
void    sub_408540(void);
void    sub_408580(void);
void    sub_4085d0(void);
void    sub_4086e0(void);
void    sub_408740(void);
void    sub_408770(void);
int32_t sub_408900(void);
void    sub_408930(void);
void    sub_408990(void);
void    sub_4089e0(void);
void    sub_408a00(void);
void    sub_408b40(void);
void    sub_408c20(void);
void    sub_408ed0(void);
void    sub_408f70(int32_t a);
void    sub_408fd0(void);
/* thiscall: ecx = liste başlığının görüntü adresi ([geçerli, baş, son]).
 * Geçerli düğümü listeden çıkarıp serbest bırakır; 1 döner, liste boşsa 0. */
int32_t sub_409230(uint32_t liste);   /* sonraki +0x1c, önceki +0x20 (431c50) */
int32_t sub_409290(uint32_t liste);   /* sonraki +0x0c, önceki +0x10 (431c38) */
int32_t sub_4092f0(uint32_t liste);   /* sonraki +0x20, önceki +0x24 (42cbf8) */
int32_t sub_409350(uint32_t liste);   /* sonraki +0x34, önceki +0x38 (431c20) */
int32_t sub_4093b0(uint32_t liste);   /* sonraki +0x10, önceki +0x14 (42cdd8) */

#endif
