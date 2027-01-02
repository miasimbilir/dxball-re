/* Ek özellik: oyun açılmadan önceki ayar ekranı ve ayar dosyası (bkz. ek_baslangic.c) */
#ifndef DXB_EK_BASLANGIC_H
#define DXB_EK_BASLANGIC_H

enum { DIL_EN, DIL_TR, DIL_FR, DIL_ES, DIL_SAY };
extern const char *const DIL_KOD[DIL_SAY];   /* "en" "tr" "fr" "es" */

typedef struct Ayarlar {
    int tam_ekran;   /* 1 tam ekran, 0 pencere */
    int dil;         /* DIL_EN (özgün) / DIL_TR / DIL_FR / DIL_ES */
    int dil_oto;     /* 1: dil işletim sisteminden seçildi, dosyaya "dil=auto" yazılır; oyuncu seçince 0 */
    int yan;         /* YAN_KAPALI / YAN_BANTLAR / YAN_YANSIMA */
    int esc;         /* 1 Esc duraklatma menüsü, 0 özgün Esc */
    int crt;         /* 1 tarama çizgileri */
    int ses;         /* efekt düzeyi 0..10 */
    char boards[64]; /* board pack (file name without .bds), "" = the game's own boards */
    int light;       /* 1: ball light (ek_light.c) */
    int muzik;       /* müzik düzeyi 0..10 */
    int tv_ses;      /* eski TV hoparlörü ses filtresi  (kaydedilmez: crt'den türetilir) */
    int sentez;      /* 1 yazılım sentezleyici (GeneralUser GS) (kaydedilmez: crt'den türetilir) */
} Ayarlar;

void ayarlar_oku(Ayarlar *a);            /* kayıt klasöründeki ayarlar.ini; yoksa varsayılanlar */
void ayarlar_yaz(const Ayarlar *a);
/* Ayar ekranını gösterir. 0: çık, 1: yeni oyun, 2: kayıttan devam. katman[dil] NULL olan dil seçilemez. */
int  baslangic_ekrani(Ayarlar *a, const char *const katman[DIL_SAY]);
/* Yazılım sentezleyicinin ses bankası (bulunamadıysa NULL: CRT açıkken müzik yine sistemin sentezleyicisiyle çalar) */
extern const char *g_ses_bankasi;

#endif
