/* p2: ses (DirectSound), bölüm düzenleyici, kaynak yükleme, PAUSED ekranı.
 * Adres aralığı 0x402c80-0x4044d0. */
#ifndef DXB_P2_SES_H
#define DXB_P2_SES_H
#include <stdint.h>
#include <stddef.h>

/* 0x42c948[50]: her girdi malloc(0x25) ile ayrılan ham bayt bloğuna gösterici.
 *   +0x00 int32  ses tamponu (özgünde IDirectSoundBuffer*; burada snd kimliği + 1, 0 = yok)
 *   +0x04 char[] WAV dosya adı (strcpy; +0x18'e kadar 20 bayt yer)
 *   +0x18 int32  GetFrequency sonucu
 *   +0x1c int32  GetPan sonucu
 *   +0x20 int32  GetVolume sonucu
 *   +0x24 uint8  kullanılmıyor */
#define P2_SES_GIRDI(i)  ((uint8_t *)PSLOT(0x42c948 + (i) * 4))
#define P2_SES_DSB(g)    (*(int32_t *)(g))
#define P2_SES_AD(g)     ((char *)(g) + 4)

void    sub_402c80(void *hwnd);
void    sub_402f20(void);
void    sub_402f90(void);
void    sub_402fb0(int32_t kimlik);
void    sub_403000(int32_t kimlik, const char *ad);
void    sub_403210(int32_t kimlik, int32_t frekans, int32_t pan, int32_t duzey);
void    sub_4032b0(int32_t kimlik, int32_t frekans, int32_t pan, int32_t duzey);
void    sub_403350(void);
void    sub_403370(int32_t kimlik);
void    sub_4033d0(void);
void    sub_403460(void);
int32_t sub_403470(const uint8_t *veri, const uint8_t **fmt, const uint8_t **pcm, uint32_t *boy);
int32_t sub_4034f0(void *ds, uint8_t *girdi, const uint8_t *fmt, uint32_t boy);
int32_t sub_403550(int32_t deger);
void    sub_403570(void);
void    sub_403660(void);
void    sub_403750(void);
void    sub_403a00(int32_t tus);
void    sub_403b60(void);
void    sub_403bd0(void);
void    sub_403d50(const char *ad);
void    sub_403d90(const char *ad);
int32_t sub_403dd0(int32_t tas);
void    sub_403ed0(int32_t bolum);
void    sub_403f00(int32_t bolum);
void    sub_403f30(int32_t etkin);
void    sub_403f70(void);
void    sub_403f80(void);
void    sub_403f90(void);
void    sub_403fa0(void);
void    sub_403fb0(void);
void    sub_403fc0(void);
void    sub_403fd0(void);
void    sub_403fe0(void);
void    sub_403ff0(void);
void    sub_4040a0(void);
void    sub_4040c0(void);
void    sub_4040e0(void);
void    sub_404100(void);
void    sub_404120(void);
void    sub_4043d0(void);

/* 0x416004..0x416024: CRT _initterm tablosu (C++ statik ilklendiriciler).
 * Özgünde 0x40e3a0 (CRT başlangıcı 0x40eaa0'dan) sırayla çağırır. */
extern void (*const p2_ilk_tablosu[9])(void);
void p2_ilklendir(void);   /* tablodaki işlevleri özgün sırayla çağırır */

/* Platform eşlemesi için yardımcılar */
extern int p2_ds_isaret, p2_birincil_isaret;   /* PSLOT(0x42ca10) / PSLOT(0x42ca14) işaretleri */
extern const void *p2_bekleyen_wav;            /* 403000 -> 4034f0: yüklenen WAV dosyası */
extern size_t p2_bekleyen_wav_boy;

#endif
