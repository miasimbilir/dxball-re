#ifndef EK_HAZIRLA_H
#define EK_HAZIRLA_H
/* RecompLauncher sözleşmesi: --prepare / --identify (bkz. ek_hazirla.c).
 * argv'de bunlardan biri varsa işi yapar ve çıkış kodunu döndürür; yoksa -1. */
int hazirla_komut(int argc, char **argv);
/* {data} klasörü: RECOMPLAUNCHER_DATA ya da programın yanındaki recompdata (yoksa NULL).
 * Sonunda ayırıcı yok. */
const char *veri_dizini(void);
const char *veri_kayit_dizini(void);   /* {data}/saves; eski {data}/kayit taşınır; {data} yoksa NULL */
#endif
