#ifndef EK_GIRIS_BAYRAK_H
#define EK_GIRIS_BAYRAK_H
#include <stdint.h>
/* Giriş ekranında emeği geçenlerin yanına piksel bayraklar (kullanıcı isteği 16.12.2026).
 * Ekran 8 bit ve palet döngülü olduğu için bayraklar 32 bit kaplamada çizilir; giriş ekranının
 * kararıp aydınlanmasına (palet solması) uyar. */
enum { BAYRAK_ABD, BAYRAK_KANADA, BAYRAK_TURK };
void giris_bayrak_temizle(void);
void giris_bayrak_ekle(int tur, int32_t x, int32_t y);   /* x,y: yazının bittiği yer ve sub_40c6b0 y'si (satırın altı) */
void giris_bayrak_kare(int giris_ekraninda);              /* her karede, durum makinesinden sonra */
#endif
