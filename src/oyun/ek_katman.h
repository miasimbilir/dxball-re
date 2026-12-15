#ifndef EK_KATMAN_H
#define EK_KATMAN_H
/* Türkçe katmanı hazırlar. paket_katman: METINLER.TXT'nin bulunduğu klasör (paketteki "tr"
 * ya da proje düzeninde ceviri/veri). Orada katmanın bütün dosyaları varsa olduğu gibi
 * kullanılır; yoksa oyundan türeyen dosyalar oyuncunun kendi dosyalarından (oyun_dizini)
 * fark tablosuyla kayıt klasöründe "tr" altına kurulur. Dönüş: kullanılacak klasör ya da
 * NULL (katman kurulamadı, Türkçe kapatılmalı). */
const char *katman_hazirla(const char *paket_katman, const char *oyun_dizini);
#endif
