/* p1: çizim listeleri, sprite kopyalama, MIDI (.MDS) çalar, palet ve PCX (0x401000-0x402c80) */
#ifndef DXB_P1_CIZIM_H
#define DXB_P1_CIZIM_H
#include <stdint.h>
#include "plat.h"

#ifdef __cplusplus
extern "C" {
#endif

/* --- kirli dikdörtgen listeleri ve sprite çizimi --- */
void    sub_401000(void);
void    sub_401080(int32_t sprite, int32_t x, int32_t y);
void    sub_401140(int32_t sprite, int32_t x, int32_t y);
void    sub_401200(int32_t sol, int32_t ust, int32_t sag, int32_t alt);
void    sub_401280(int32_t sol, int32_t ust, int32_t sag, int32_t alt);
void    sub_401350(int32_t sol, int32_t ust, int32_t sag, int32_t alt);
void    sub_401430(void);
void    sub_401630(DDSurf *kaynak);
void    sub_401640(DDSurf *hedef);
void    sub_401650(void);
void    sub_401700(void);
void    sub_401930(int32_t bas, int32_t son);

/* --- MIDI akışı (.MDS); iç nesneler p1_cizim.c'de tanımlı --- */
int32_t sub_401a20(void **cikis, const char *ad, int32_t boy, uint32_t bayrak);
int32_t sub_401b60(void *mids, const uint8_t *veri, uint32_t boy);
int32_t sub_401d60(void *kaynak, void *baslik);
int32_t sub_401e40(void *mids);
int32_t sub_401ea0(void *mids, uint32_t bayrak);
int32_t sub_401fe0(void *mids);
int32_t sub_402030(void *mids);
void    sub_4020c0(uintptr_t akis, uint32_t mesaj, uintptr_t ornek, void *p1, uintptr_t p2);
int32_t sub_402100(const char *ad, int32_t cal);
void    sub_4021a0(void);
void    sub_4021d0(void);
void    sub_402200(void);

/* --- zamanlama, palet, PCX --- */
void    sub_402240(int32_t kare);
void    sub_4022b0(void);
void    sub_402320(const char *ad);
void    sub_4023e0(const char *ad);
void    sub_402490(DDSurf *yuzey, const char *ad, int32_t palet, int32_t x, int32_t y);
void    sub_402710(DDSurf *yuzey, int32_t renk);
void    sub_402770(int32_t bekle, int32_t adim, int32_t bas, int32_t son, int32_t kip);
void    sub_402a50(int32_t bas, int32_t son, int32_t kip);
void    sub_402af0(int32_t bas, int32_t son, int32_t kip);
void    sub_402ba0(int32_t dizin, int32_t say, int32_t *dizi);
void    sub_402c10(int32_t dizin, int32_t r, int32_t g, int32_t b);
void    sub_402c60(void *hwnd);

/* p1 yardımcıları */
extern int p1_palet_kirli;          /* SetEntries sonrası henüz ekrana basılmadı */
void    p1_dikey_bosluk_bekle(void); /* IDirectDraw::WaitForVerticalBlank karşılığı */

#ifdef __cplusplus
}
#endif
#endif
