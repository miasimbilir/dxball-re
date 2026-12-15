/* p3: oynanışın çekirdeği (0x4044d0-0x405c80): kare güncellemesi, top fiziği, tuğla çizimi */
#ifndef DXB_P3_OYUN1_H
#define DXB_P3_OYUN1_H
#include <stdint.h>

/*
 * Top düğümü: özgünde operator new(0x3c) ile ayrılan çift bağlı liste öğesi.
 * Liste: PSLOT(0x431c24) baş, PSLOT(0x431c28) son, PSLOT(0x431c20) gezici
 * ("geçerli top"; işlevler bu genel göstericiyle çalışır), D32(0x42cbf0) top sayısı.
 * Yorumdaki sayılar özgün alan uzaklıkları (64 bitte göstericiler büyür, o yüzden
 * bu yapıya HER parça alan adıyla erişmeli).
 */
typedef struct DXTop {
    int32_t x;          /* +0x00 sol kenar */
    int32_t y;          /* +0x04 üst kenar */
    int32_t eski_x;     /* +0x08 önceki karedeki x */
    int32_t eski_y;     /* +0x0c önceki karedeki y */
    int32_t vx;         /* +0x10 adım (piksel/kare) */
    int32_t vy;         /* +0x14 */
    int32_t sprite;     /* +0x18 sprite no: 1 normal, 0x3d ateş topu, 0x37 (42cdcc ile) */
    int32_t aci;        /* +0x1c derece: 30..150 (raket vuruşuna göre) */
    int32_t hiz;        /* +0x20 4..9, başlangıç 5 */
    int32_t sekme;      /* +0x24 sekme sayacı; 40'ı geçip rakete değince hız+1 */
    int32_t yapisik;    /* +0x28 rakete yapışık mı (yakalama) */
    int32_t ofs;        /* +0x2c yapışıkken raket merkezine göre x farkı */
    int32_t bos_sekme;  /* +0x30 raket dokunuşundan beri sekme; >300 ise 4084b0 */
    struct DXTop *next; /* +0x34 */
    struct DXTop *prev; /* +0x38 */
} DXTop;

void    sub_4044d0(void);
void    sub_404ad0(int32_t tus);
void    sub_404d70(void);
void    sub_404e80(void);
void    sub_405710(void);
int32_t sub_405910(int32_t x, int32_t y);
void    sub_405a00(void);
void    sub_405a70(void);
void    sub_405a90(int32_t yalniz_yuzey);
void    sub_405ad0(int32_t sutun, int32_t satir, int32_t yalniz_yuzey);

/* yardımcılar */
int32_t p3_abs(int32_t v);
void    p3_top_sesi(int32_t ses);

#endif
