/*
 * Ek özellik (özgünde yok): "kaydet ve çık" / "kaldığın bölümden devam et".
 *
 * Kaydedilen: bölüm numarası (0x42ca54), skor (0x431cbc), can (0x431ca8).
 * Devam edilince bölümün başından aynı skor ve canla başlanır; kayıt yüklenince silinir
 * (bir bölümü kaydedip tekrar tekrar denemek mümkün olmasın).
 * Kanca: yeni oyun başlatan sub_404120, değerleri sıfırladıktan hemen sonra ek_devam_uygula'yı çağırır.
 */
#include "oyun.h"
#include "ek_devam.h"

#define DOSYA "continue.ini"   /* 0.1.0'da devam.ini (açılışta taşınır) */

static int g_bekleyen;     /* açılış ekranında "devam et" seçildi: ilk yeni oyunda uygula */

int devam_oku(Devam *d)
{
    FILE *f = plat_fopen_save(DOSYA, "rb");
    if (!f) return 0;
    char satir[96];
    int b = -1, c = -1; unsigned long s = 0; int s_ok = 0;
    d->boards[0] = 0;
    while (fgets(satir, sizeof satir, f)) {
        if (!strncmp(satir, "boards=", 7)) {
            satir[strcspn(satir, "\r\n")] = 0;
            snprintf(d->boards, sizeof d->boards, "%.63s", satir + 7);
            continue;
        }
        if (sscanf(satir, "bolum=%d", &b) == 1) continue;
        if (sscanf(satir, "skor=%lu", &s) == 1) { s_ok = 1; continue; }
        sscanf(satir, "can=%d", &c);
    }
    fclose(f);
    if (d->boards[0] && boards_find(d->boards) < 0) return 0;   /* paketi artık yok: kayıt durur, sunulmaz */
    if (b < 0 || b > 0x31 || c < 1 || c > 20 || !s_ok) return 0;
    d->bolum = b; d->skor = (uint32_t)s; d->can = c;
    return 1;
}

int devam_kaydet(void)
{
    /* yalnız oyun sırasında ve geçiş dışında anlamlı */
    if (D32(0x431fd0) != 1) return 0;
    FILE *f = plat_fopen_save(DOSYA, "wb");
    if (!f) return 0;
    fprintf(f, "# DX-Ball recomp devam kaydi\nbolum=%d\nskor=%lu\ncan=%d\nboards=%s\n",
            D32(0x42ca54), (unsigned long)DU32(0x431cbc), D32(0x431ca8) > 0 ? D32(0x431ca8) : 1, boards_selected());
    fclose(f);
    return 1;
}

void devam_sec(int evet) { g_bekleyen = evet; }

void ek_devam_uygula(void)
{
    if (!g_bekleyen) return;
    g_bekleyen = 0;
    Devam d;
    if (!devam_oku(&d)) return;
    D32(0x42ca54) = d.bolum;
    DU32(0x431cbc) = d.skor;
    D32(0x431ca8) = d.can;
    plat_save_sil(DOSYA);          /* tek kullanımlık */
}
