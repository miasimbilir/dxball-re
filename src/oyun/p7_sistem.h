/* p7: sistem (0x40b2d0-0x40dbf0): sprite bankaları, yazı, DirectDraw kurulumu,
 * WinMain/WindowProc, açı tabloları, zamanlayıcı, dosya okuma. */
#ifndef DXB_P7_SISTEM_H
#define DXB_P7_SISTEM_H
#include <stdint.h>
#include "plat.h"

/* Sprite bankası girdisi (özgünde malloc(0x2d) ile ayrılan yapı).
 * Bankalar 0x433d18'den başlar: 3 banka x 0x418 bayt
 *   +0x000 girdi göstericileri [255]  -> P7_SPRITE(banka, i)
 *   +0x3fc girdi sayısı (dosyadaki sayı)
 *   +0x400 bayrak (1: video belleği, kayıpta 40bd00 yeniden yükler)
 *   +0x404 .sbk dosya adı (en çok 20 bayt)
 * Diğer parçalar alanlara özgün ofsetleriyle değil bu yapıyla erişmeli. */
typedef struct P7Sprite {
    DDSurf  *surf;    /* +0x00 IDirectDrawSurface */
    int32_t  u04;     /* +0x04 hiç kullanılmıyor */
    int32_t  w;       /* +0x08 genişlik */
    int32_t  h;       /* +0x0c yükseklik */
    int32_t  pitch;   /* +0x10 lPitch */
    DDRect   rect;    /* +0x14 {0, 0, w, h} */
    uint8_t  ck;      /* +0x24 dosyadaki bayt (yazı tipinde karakter kodu) */
    int32_t  alt;     /* +0x28 dosyadaki dword (yazı tipinde taban çizgisi altı) */
} P7Sprite;

#define P7_BANKA(b)       (0x433d18u + (uint32_t)(b) * 0x418u)
#define P7_SPRITE(b, i)   ((P7Sprite *)PSLOT(P7_BANKA(b) + (uint32_t)(i) * 4u))

void     sub_40b2d0(void);
void     sub_40ba40(void);
void     sub_40bbf0(int32_t a);
void     sub_40bc90(void);
void     sub_40bcc0(void);
void     sub_40bd00(void);
void     sub_40bd60(DDSurf *s);
void     sub_40bd70(int32_t banka);
void     sub_40bd80(int32_t banka);
void     sub_40bd90(int32_t i, int32_t x, int32_t y);
void     sub_40bdd0(int32_t i, int32_t x, int32_t y);
void     sub_40be10(int32_t i, int32_t x, int32_t y, int32_t w, int32_t h);
void     sub_40c080(int32_t banka, int32_t bayrak, const char *ad);
void     sub_40c510(int32_t i);
int32_t  sub_40c5a0(int32_t ch, int32_t x, int32_t y);
int32_t  sub_40c660(int32_t ch);
void     sub_40c6b0(int32_t x, int32_t y, int32_t n, const char *s);
void     sub_40c720(int32_t x, int32_t y, int32_t n, const char *s);
int32_t  sub_40c760(int32_t n, const char *s);
int32_t  sub_40c810(void *hinst, int32_t ncmdshow);
int32_t  sub_40cc60(void *hinst, int32_t ncmdshow);
int32_t  sub_40d010(void *hinst, void *hprev, const char *cmdline, int32_t ncmdshow);
int32_t  sub_40d130(void *hwnd, uint32_t msg, uint32_t wparam, int32_t lparam);
int32_t  sub_40d4b0(void);
void     sub_40d500(void);
void     sub_40d520(int32_t n);
void     sub_40d550(int32_t i, int32_t l, int32_t t, int32_t r, int32_t b);
int32_t  sub_40d590(int32_t x, int32_t y);
int32_t  sub_40d5e0(int32_t l1, int32_t t1, int32_t r1, int32_t b1,
                    int32_t l2, int32_t t2, int32_t r2, int32_t b2);
void     sub_40d6b0(void);
int32_t  sub_40d710(int32_t aci);
int32_t  sub_40d740(int32_t aci);
double   sub_40d770(int32_t aci);
double   sub_40d7b0(int32_t aci);
int32_t  sub_40d7f0(int32_t taban, int32_t aci, int32_t r);
int32_t  sub_40d820(int32_t taban, int32_t aci, int32_t r);
void     sub_40d850(DDSurf *s, int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t renk);
void     sub_40d990(DDSurf *s, int32_t l, int32_t t, int32_t r, int32_t b, int32_t renk);
void    *sub_40d9f0(const char *ad, void *tampon, int32_t ayir);
uint32_t sub_40db20(void);
int32_t  sub_40db80(uint32_t t, uint32_t sure);
void     sub_40dba0(void);
int32_t  sub_40dbe0(void *guid, void **out, void *outer);
int32_t  sub_40dbe6(void *guid, void **out, void *outer);

/* yardımcılar */
int32_t  p7_aci_indis(int32_t aci);
int32_t  p7_def_window_proc(void *hwnd, uint32_t msg, uint32_t wparam, int32_t lparam);

#endif
