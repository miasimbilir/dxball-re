/*
 * Özgün DXBALL.EXE'nin veri bölümlerinin (.rdata 0x415000 + .data 0x416000..0x437290)
 * bellek görüntüsü. Görüntü, oyuncunun kendi DXBALL.EXE dosyasından yüklenir
 * (mem_load_exe); koda ya da pakete oyun verisi konmaz.
 *
 * Erişim özgün adreslerle yapılır, böylece tablolar, yapı dizileri ve hatta
 * dizi taşmaları özgündeki gibi davranır:
 *     D32(0x4349c8) = 1;            // dword  [0x4349c8]
 *     D8(0x42c148 + i * 4)          // byte   [i*4 + 0x42c148]
 *     (const char *)DPTR(0x4163a4)  // "mainmenu.sbk"
 *
 * 64 bitte bir gösterici 4 bayta sığmaz. Bu yüzden gösterici tutan dword
 * yuvaları (DirectDraw nesneleri, malloc sonuçları, FILE* ...) görüntüde değil,
 * yan tabloda tutulur:  PSLOT(0x4349ac) = plat_screen();
 * Bir yuva bir yerde gösterici olarak kullanılıyorsa HER erişimde PSLOT kullanılır.
 * Bilinen gösterici yuvaları: cozumleme/pslot.txt
 */
#ifndef DXB_MEM_H
#define DXB_MEM_H

#include <stddef.h>
#include <stdint.h>

#define IMG_BASE 0x415000u
#define IMG_END  0x437290u
#define IMG_SIZE (IMG_END - IMG_BASE)

#ifdef __cplusplus
extern "C" {
#endif

extern uint8_t *g_img;                 /* IMG_SIZE bayt, 16 bayt hizalı */
extern void    *g_pslot[IMG_SIZE / 4];

/* Dosyayı doğrular (boy + SHA-256) ve görüntüyü doldurur. 0: tamam, <0: hata */
int mem_load_exe(const char *path);
int mem_exe_tanidik_boy(long boy);      /* desteklenen bir sürümün EXE boyu mu (1.07, 1.09) */
const char *mem_surum(void);
const char *mem_exe_surum_bul(const uint8_t *d, size_t n);   /* "1.09", "1.07" ya da NULL */
void mem_sha256_hex(const uint8_t *d, size_t n, char out[65]);            /* yüklenen EXE'nin sürümü ("1.07", "1.09") */
const char *mem_error(void);

#ifdef __cplusplus
}
#endif

#define DPTR(a)  (g_img + ((uint32_t)(a) - IMG_BASE))
#define D8(a)    (*(uint8_t  *)DPTR(a))
#define DS8(a)   (*(int8_t   *)DPTR(a))
#define D16(a)   (*(int16_t  *)DPTR(a))
#define DU16(a)  (*(uint16_t *)DPTR(a))
#define D32(a)   (*(int32_t  *)DPTR(a))
#define DU32(a)  (*(uint32_t *)DPTR(a))
#define DF32(a)  (*(float    *)DPTR(a))
#define DF64(a)  (*(double   *)DPTR(a))
#define PSLOT(a) (g_pslot[((uint32_t)(a) - IMG_BASE) >> 2])

#endif
