#ifndef EK_KATMAN_H
#define EK_KATMAN_H
/* Bir dilin çeviri katmanını hazırlar (dil: "tr", "fr", "es"). paket_katman: o dilin METINLER.TXT'sinin
 * bulunduğu klasör (paketteki "tr"/"fr"/"es" ya da proje düzeninde ceviri/veri, ceviri/diller/<dil>).
 * Orada katmanın bütün dosyaları varsa olduğu gibi kullanılır; yoksa oyundan türeyen dosyalar
 * oyuncunun kendi dosyalarından (oyun_dizini) fark tablosuyla kayıt klasöründe <dil> altına kurulur.
 * Dönüş: kullanılacak klasör ya da NULL (katman kurulamadı, o dil kapatılmalı). */
const char *katman_hazirla(const char *dil, const char *paket_katman, const char *oyun_dizini);
#endif
