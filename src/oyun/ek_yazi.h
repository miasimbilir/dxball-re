/* Ek: .SBK yazı tiplerini 32 bit çizen ortak yardımcılar (bkz. ek_yazi.c) */
#ifndef DXB_EK_YAZI_H
#define DXB_EK_YAZI_H
#include <stdint.h>

typedef struct { int w, h, alt; uint8_t ck; uint32_t *px; } Glif;   /* px: 0 saydam */
typedef struct { Glif *g; int n; } Yazi;
/* Krom (THEFONT) düğme/menü yazıları %80 yumuşak küçültülür (kullanıcı: %100 kalabalık, %60 çok küçük) */
#define DUGME_OLCEK 0.8f
enum { RENK_NORMAL, RENK_ALTIN, RENK_PARLAK, RENK_SOLUK };

int         palet_oku(const char *ad, uint32_t pal[256]);       /* oyun klasöründeki PCX'in paleti */
int         yazi_yukle(Yazi *y, const char *dizin, const char *ad, const uint32_t pal[256]);
void        yazi_bosalt(Yazi *y);
const Glif *glif(const Yazi *y, uint8_t c);
int         genislik(const Yazi *y, const char *s);
uint32_t    renk_donustur(uint32_t c, int kip);
void        yaz(const Yazi *y, uint32_t *buf, int x, int taban, const char *s, int kip);
void        yaz_orta(const Yazi *y, uint32_t *buf, int x, int taban, const char *s, int kip);
int         genislik_olcekli(const Yazi *y, const char *s, float o);
void        yaz_olcekli(const Yazi *y, uint32_t *buf, int x0, int taban, const char *s, int kip, float o);
void        yaz_orta_olcekli(const Yazi *y, uint32_t *buf, int x, int taban, const char *s, int kip, float o);
void        bayrak_ciz(uint32_t *buf, int x0, int y0);       /* Türk bayrağı 22x15 */
void        bayrak_fransa_ciz(uint32_t *buf, int x0, int y0);
void        bayrak_ispanya_ciz(uint32_t *buf, int x0, int y0);
void        bayrak_abd_ciz(uint32_t *buf, int x0, int y0);   /* ABD bayrağı 22x15 */
void        bayrak_kanada_ciz(uint32_t *buf, int x0, int y0);   /* Kanada bayrağı 22x15 */
const char *T(const char *utf8);                             /* UTF-8 -> cp1254, döngüsel tampon */

#endif
