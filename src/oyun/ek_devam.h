/* Ek özellik: kaydet ve çık / kaldığın bölümden devam et (bkz. ek_devam.c) */
#ifndef DXB_EK_DEVAM_H
#define DXB_EK_DEVAM_H
#include <stdint.h>

typedef struct Devam { int bolum; uint32_t skor; int can; char boards[64]; } Devam;   /* boards: paket adı, "" özgün */

int  devam_oku(Devam *d);        /* 1: geçerli kayıt var */
int  devam_kaydet(void);         /* oyun sırasında bölüm/skor/can kaydeder */
void devam_sec(int evet);        /* açılış ekranında "devam et" seçildi */
void ek_devam_uygula(void);      /* sub_404120 içinden: seçildiyse kaydı uygula ve sil */

#endif
