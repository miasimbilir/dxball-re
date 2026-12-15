/*
 * Özgün programa gömülü MSVC 5.0 C kütüphanesi işlevlerinin karşılıkları.
 * Davranışın birebir kalması gereken yerler (rand) MSVC'nin formülüyle yazıldı.
 *
 * Özgün adres -> karşılık:
 *   40df30 operator delete  -> free           40df40 operator new -> malloc
 *   40e2a0 free             -> free           40e2f0 malloc       -> malloc
 *   40e190 fopen            -> crt_fopen (oyun klasöründe, harf duyarsız)
 *   40df50 fclose  40e0c0 fseek  40e580 fread  40e6c0 fwrite  -> stdio
 *   40dfd0 _filbuf (getc'nin yavaş yolu) -> getc kullanın
 *   40e3d0 exit    40e550 _ftol (sıfıra doğru keser) -> crt_ftol
 *   40e810 _access -> crt_access     40e860 toupper   40e960 tolower
 *   40ea60 srand   40ea70 rand  -> crt_srand / crt_rand
 *   4145e0 _itoa   414690 _ultoa -> crt_itoa / crt_ultoa
 */
#ifndef DXB_CRT_H
#define DXB_CRT_H
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef __cplusplus
extern "C" {
#endif

void     crt_srand(uint32_t seed);
int      crt_rand(void);                 /* 0..32767, MSVC LCG; tohum 0x417c74 yerine iç durum */
int32_t  crt_ftol(double x);             /* x87 fistp, kesme kipinde */
char    *crt_itoa(int value, char *buf, int radix);
char    *crt_ultoa(uint32_t value, char *buf, int radix);
FILE    *crt_fopen(const char *name, const char *mode);   /* "wb" kayıt klasörüne */
int      crt_access(const char *name, int mode);

#ifdef __cplusplus
}
#endif
#endif
