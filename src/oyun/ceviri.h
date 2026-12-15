/*
 * Türkçe çeviri katmanı.
 *
 * Metinler katman klasöründeki METINLER.TXT'ten (UTF-8) okunur:
 *     0x4166a0 = Yüksek skor yaptın!
 * '#' ile başlayan satırlar yorumdur, '\n' yerine yazılan "\\n" satır sonu olur.
 * Türkçe harfler yazı tiplerindeki cp1254 kodlarına çevrilir (Ç=0xC7 ...).
 * Çeviri yoksa ya da kapalıysa özgün metin (veri görüntüsünden) döner.
 */
#ifndef DXB_CEVIRI_H
#define DXB_CEVIRI_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Katman klasöründen METINLER.TXT'i yükler. 1: Türkçe etkin */
int         ceviri_yukle(void);
int         ceviri_acik(void);
/* Özgün adresteki metnin (varsa) çevirisi, cp1254 */
const char *metin(uint32_t adres);
/* Çağrıda sabit verilen uzunluk n; çeviri varsa çevirinin uzunluğu */
int32_t     metin_uz(uint32_t adres, int32_t n);
/* Adı verilen ek metin (özgünde olmayan satırlar: "cevirmen" vb.); yoksa NULL */
const char *ek_metin(const char *ad);
/* UTF-8 metni yazı tiplerinin cp1254 kodlarına çevirir (malloc; free ile bırakılır) */
char       *ceviri_cp1254(const char *utf8);

#ifdef __cplusplus
}
#endif
#endif
