#include "oyun.h"
#include "ek_devam.h"

/* ------------------------------------------------------------ yardımcılar */

int p2_ds_isaret, p2_birincil_isaret;
const void *p2_bekleyen_wav;
size_t p2_bekleyen_wav_boy;

#define P2_DSERR_ALLOCATED  ((int32_t)0x8878000a)
#define P2_DSERR_NODRIVER   ((int32_t)0x88780078)
#define P2_DSERR_BUFFERLOST ((int32_t)0x88780096)
#define P2_DSERR_GENERIC    ((int32_t)0x80004005)

/* MessageBoxA karşılığı: stderr'e yazar. Kullanıcı yok; YESNO'da "Evet"
 * (sessiz devam), ABORTRETRYIGNORE'da "Yoksay" (sessiz devam) döner. */
int32_t p2_mesaj_kutusu(const char *metin, uint32_t tur)
{
    fprintf(stderr, "%s: %s\n", (const char *)DPTR(0x41639c), metin);
    switch (tur & 0xf) {
    case 4:  return 6;   /* MB_YESNO -> IDYES */
    case 2:  return 5;   /* MB_ABORTRETRYIGNORE -> IDIGNORE */
    default: return 1;   /* IDOK */
    }
}

/* DirectSoundCreate(NULL, &0x42ca10, NULL) */
int32_t p2_ds_olustur(void)
{
    if (snd_init() != 0) {
        PSLOT(0x42ca10) = NULL;
        return P2_DSERR_NODRIVER;
    }
    PSLOT(0x42ca10) = &p2_ds_isaret;
    return 0;
}

/* IDirectSound::Release */
void p2_ds_birak(void)
{
    snd_shutdown();
}

/* Birincil yüzeye Blt: clipper bağlıysa (pencere kipi) kırpmalı kopya */
void p2_blt(DDSurf *dst, const DDRect *drect, DDSurf *src, const DDRect *srect, uint32_t flags)
{
    if (dst == plat_screen() && PSLOT(0x4349bc) != NULL)
        dds_blt_clipped(dst, drect, src, srect, flags);
    else
        dds_blt(dst, drect, src, srect, flags, 0);
}

/* 16 baytlık nesneyi sıfırlar (4 dword; bazıları gösterici yuvası) */
void p2_sifirla16(uint32_t adres)
{
    for (uint32_t k = 0; k < 16; k += 4) {
        D32(adres + k) = 0;
        PSLOT(adres + k) = NULL;
    }
}

/* ------------------------------------------------------------------ ses */

/* 0x402c80: DirectSound kurulumu (IDirectSound, birincil tampon), sesleri yeniden yükler */
void sub_402c80(void *hwnd)
{
    int32_t hr, r;
    int tekrar;
    char ad[0x104];

    (void)hwnd;
    if (PSLOT(0x42ca10) != NULL)
        return;

    tekrar = 1;
    do {
        hr = p2_ds_olustur();
        if (PSLOT(0x4349a8) != NULL) {
            if (hr != 0) goto ds_sifirla;
            tekrar = 0;
        } else if (hr == P2_DSERR_ALLOCATED) {
            r = p2_mesaj_kutusu((const char *)DPTR(0x416204), 0x42);
            if (r == 3) exit(0xa);
            else if (r == 5) goto ds_sifirla;
            /* RETRY ve diğerleri: yeniden dene */
        } else if (hr == P2_DSERR_NODRIVER) {
            r = p2_mesaj_kutusu((const char *)DPTR(0x4162d0), 0x24);
            if (r == 7) exit(0xb);
            goto ds_sifirla;
        } else if (hr == 0) {
            tekrar = 0;
        } else {
            r = p2_mesaj_kutusu((const char *)DPTR(0x416334), 0x24);
            if (r == 7) exit(0xc);
            goto ds_sifirla;
        }
    } while (tekrar != 0);

    /* IDirectSound::SetCooperativeLevel(hwnd, DSSCL_NORMAL) -> hiçbir şey */
    hr = 0;
    if (PSLOT(0x4349a8) != NULL) {
        if (hr != 0) goto ds_birak;
    } else if (hr != 0) {
        r = p2_mesaj_kutusu((const char *)DPTR(0x416170), 0x24);
        if (r == 6) goto ds_birak;
        if (r != 7) goto ds_birak;
        exit(0xd);
    }

    /* CreateSoundBuffer(DSBUFFERDESC{0x14, DSBCAPS_PRIMARYBUFFER}, &0x42ca14) */
    PSLOT(0x42ca14) = &p2_birincil_isaret;
    hr = 0;
    if (PSLOT(0x4349a8) != NULL) {
        if (hr != 0) goto birincil_birak;
    } else if (hr != 0) {
        r = p2_mesaj_kutusu((const char *)DPTR(0x416070), 0x24);
        if (r == 6) goto birincil_birak;
        if (r != 7) goto birincil_birak;
        exit(0xd);
    }

    /* birincil tampon Play(0, 0, DSBPLAY_LOOPING) -> hiçbir şey */
    hr = 0;
    if (PSLOT(0x4349a8) != NULL) {
        if (hr != 0) goto birincil_birak2;
    } else if (hr != 0) {
        r = p2_mesaj_kutusu((const char *)DPTR(0x4160ec), 0x24);
        if (r == 6) goto birincil_birak2;
        if (r != 7) goto birincil_birak2;
        exit(0xd);
    }

    /* 0x402e91: yüklü sesleri yeni nesneyle yeniden oluştur */
    for (int32_t i = 0; i < 50; i++) {
        uint8_t *g = P2_SES_GIRDI(i);
        if (g != NULL) {
            strcpy(ad, P2_SES_AD(g));
            sub_403000(i, ad);
        }
    }
    return;

birincil_birak:     /* 0x402def */
    if (PSLOT(0x42ca14) != NULL) {
        PSLOT(0x42ca14) = NULL;     /* Release: hiçbir şey */
    }
ds_birak:           /* 0x402e04 / 0x402e75 */
    p2_ds_birak();
    PSLOT(0x42ca10) = NULL;
    return;

birincil_birak2:    /* 0x402e64 */
    PSLOT(0x42ca14) = NULL;
    p2_ds_birak();
ds_sifirla:         /* 0x402e80 */
    PSLOT(0x42ca10) = NULL;
}

/* 0x402f20: tüm sesleri durdurur, ses tamponlarını ve DirectSound'u bırakır */
void sub_402f20(void)
{
    sub_403350();
    for (int32_t i = 0; i < 50; i++) {
        uint8_t *g = P2_SES_GIRDI(i);
        if (g != NULL && P2_SES_DSB(g) != 0) {
            snd_release(P2_SES_DSB(g) - 1);
            P2_SES_DSB(P2_SES_GIRDI(i)) = 0;
        }
    }
    if (PSLOT(0x42ca14) != NULL) {
        PSLOT(0x42ca14) = NULL;     /* birincil Release */
    }
    if (PSLOT(0x42ca10) != NULL) {
        p2_ds_birak();
        PSLOT(0x42ca10) = NULL;
    }
}

/* 0x402f90: 50 ses girdisinin hepsini siler */
void sub_402f90(void)
{
    for (int32_t i = 0; i < 0x32; i++)
        sub_402fb0(i);
}

/* 0x402fb0: bir ses girdisini siler (tampon + yapı) */
void sub_402fb0(int32_t kimlik)
{
    uint8_t *g = P2_SES_GIRDI(kimlik);
    if (g == NULL)
        return;
    if (PSLOT(0x42ca10) != NULL && P2_SES_DSB(g) != 0) {
        snd_release(P2_SES_DSB(g) - 1);
        P2_SES_DSB(P2_SES_GIRDI(kimlik)) = 0;
    }
    free(P2_SES_GIRDI(kimlik));
    PSLOT(0x42c948 + kimlik * 4) = NULL;
}

/* 0x403000: WAV dosyasından ses girdisi oluşturur (kimlik, dosya adı) */
void sub_403000(int32_t kimlik, const char *ad)
{
    uint8_t *g, *veri;
    const uint8_t *fmt = NULL, *pcm = NULL;
    uint32_t boy = 0;

    sub_402fb0(kimlik);
    g = (uint8_t *)malloc(0x25);
    if (g == NULL)
        exit(1);
    PSLOT(0x42c948 + kimlik * 4) = g;

    veri = (uint8_t *)sub_40d9f0(ad, NULL, 1);
    if (veri == NULL) {
        /* ÖZGÜN HATA: yapı serbest bırakılıyor ama dizideki gösterici silinmiyor */
        free(P2_SES_GIRDI(kimlik));
        return;
    }

    if (sub_403470(veri, &fmt, &pcm, &boy) == 0)
        goto hata;

    if (PSLOT(0x42ca10) == NULL) {
        P2_SES_DSB(P2_SES_GIRDI(kimlik)) = 0;
    } else {
        p2_bekleyen_wav = veri;
        p2_bekleyen_wav_boy = (size_t)8 + *(const uint32_t *)(veri + 4);
        int32_t hr = sub_4034f0(PSLOT(0x42ca10), P2_SES_GIRDI(kimlik), fmt, boy);
        p2_bekleyen_wav = NULL;
        p2_bekleyen_wav_boy = 0;
        if (hr != 0)
            goto hata;

        /* Lock(0, boy) + iki parçalı memcpy + Unlock: tampon snd_create_wav ile
         * dolduruldu; Lock her zaman başarılı. */
        g = P2_SES_GIRDI(kimlik);
        /* GetFrequency(+0x18), GetPan(+0x1c), GetVolume(+0x20): DirectSound'un
         * yeni tampon için verdiği değerler (biçimdeki örnekleme hızı, 0, 0) */
        *(int32_t *)(g + 0x18) = fmt ? *(const int32_t *)(fmt + 4) : 0;
        *(int32_t *)(g + 0x1c) = 0;
        *(int32_t *)(g + 0x20) = 0;
    }
    free(veri);
    strcpy(P2_SES_AD(P2_SES_GIRDI(kimlik)), ad);
    return;

hata:
    free(veri);
    /* ÖZGÜN HATA: dizideki gösterici serbest bırakılan yapıyı göstermeye devam eder */
    free(P2_SES_GIRDI(kimlik));
}

/* 0x403210: sesi çalar (kimlik, frekans, pan, düzey; 0 olan değer değiştirilmez) */
void sub_403210(int32_t kimlik, int32_t frekans, int32_t pan, int32_t duzey)
{
    uint8_t *g;
    int32_t hr;

    if (PSLOT(0x42ca10) == NULL)
        return;
    g = P2_SES_GIRDI(kimlik);
    if (g == NULL)
        return;
    if (frekans != 0)
        snd_set_frequency(P2_SES_DSB(g) - 1, (uint32_t)frekans);
    if (pan != 0)
        snd_set_pan(P2_SES_DSB(P2_SES_GIRDI(kimlik)) - 1, pan);
    if (duzey != 0)
        snd_set_volume(P2_SES_DSB(P2_SES_GIRDI(kimlik)) - 1, duzey);
    snd_play(P2_SES_DSB(P2_SES_GIRDI(kimlik)) - 1, 0);
    hr = 0;
    if (hr == 2 || hr == P2_DSERR_BUFFERLOST) {
        sub_4033d0();
        snd_play(P2_SES_DSB(P2_SES_GIRDI(kimlik)) - 1, 0);
    }
}

/* 0x4032b0: sesi döngülü çalar (kimlik, frekans, pan, düzey) */
void sub_4032b0(int32_t kimlik, int32_t frekans, int32_t pan, int32_t duzey)
{
    uint8_t *g;
    int32_t hr;

    if (PSLOT(0x42ca10) == NULL)
        return;
    g = P2_SES_GIRDI(kimlik);
    if (g == NULL)
        return;
    if (frekans != 0)
        snd_set_frequency(P2_SES_DSB(g) - 1, (uint32_t)frekans);
    if (pan != 0)
        snd_set_pan(P2_SES_DSB(P2_SES_GIRDI(kimlik)) - 1, pan);
    if (duzey != 0)
        snd_set_volume(P2_SES_DSB(P2_SES_GIRDI(kimlik)) - 1, duzey);
    snd_play(P2_SES_DSB(P2_SES_GIRDI(kimlik)) - 1, DSBPLAY_LOOPING);
    hr = 0;
    if (hr == 2 || hr == P2_DSERR_BUFFERLOST) {
        sub_4033d0();
        snd_play(P2_SES_DSB(P2_SES_GIRDI(kimlik)) - 1, DSBPLAY_LOOPING);
    }
}

/* 0x403350: 50 sesin hepsini durdurur */
void sub_403350(void)
{
    for (int32_t i = 0; i < 0x32; i++)
        sub_403370(i);
}

/* 0x403370: sesi durdurur ve konumu başa alır */
void sub_403370(int32_t kimlik)
{
    uint8_t *g;
    uint32_t durum;

    if (PSLOT(0x42ca10) == NULL)
        return;
    g = P2_SES_GIRDI(kimlik);
    if (g == NULL)
        return;
    durum = snd_status(P2_SES_DSB(g) - 1);
    if (durum & 2)          /* DSBSTATUS_BUFFERLOST */
        sub_4033d0();
    snd_stop(P2_SES_DSB(P2_SES_GIRDI(kimlik)) - 1);
    snd_set_position(P2_SES_DSB(P2_SES_GIRDI(kimlik)) - 1, 0);
}

/* 0x4033d0: kaybolan ses tamponlarını Restore edip dosyadan yeniden yükler */
void sub_4033d0(void)
{
    char ad[0x104];

    if (PSLOT(0x42ca10) == NULL)
        return;
    for (int32_t i = 0; i < 50; i++) {
        uint8_t *g = P2_SES_GIRDI(i);
        if (g == NULL)
            continue;
        if ((snd_status(P2_SES_DSB(g) - 1) & 2) == 0)
            continue;
        /* Restore -> DS_OK */
        strcpy(ad, P2_SES_AD(P2_SES_GIRDI(i)));
        sub_403000(i, ad);
    }
}

/* 0x403460: tüm sesleri siler, DirectSound'u kapatır */
void sub_403460(void)
{
    sub_402f90();
    sub_402f20();
}

/* 0x403470: RIFF/WAVE ayrıştırır; 'fmt ' ve 'data' parçalarını bulur. 1: bulundu */
int32_t sub_403470(const uint8_t *veri, const uint8_t **fmt, const uint8_t **pcm, uint32_t *boy)
{
    uint32_t riff = *(const uint32_t *)veri;
    uint32_t uzunluk = *(const uint32_t *)(veri + 4);
    uint32_t wave = *(const uint32_t *)(veri + 8);
    const uint8_t *p = veri + 12;
    const uint8_t *son;

    if (riff != 0x46464952 || wave != 0x45564157)
        return 0;
    son = p + uzunluk - 4;
    if (p >= son)
        return 0;
    do {
        uint32_t kim = *(const uint32_t *)p;
        uint32_t n = *(const uint32_t *)(p + 4);
        p += 8;
        if (kim == 0x20746d66) {            /* 'fmt ' */
            if (n < 0xe)
                return 0;
            *fmt = p;
        } else if (kim == 0x61746164) {     /* 'data' */
            *pcm = p;
            *boy = n;
            return 1;
        }
        p += (n + 1) & 0xfffffffeu;
    } while (p < son);
    return 0;
}

/* 0x4034f0: IDirectSound::CreateSoundBuffer (DSBUFFERDESC: boy 0x14, bayrak 0xe2) */
int32_t sub_4034f0(void *ds, uint8_t *girdi, const uint8_t *fmt, uint32_t boy)
{
    int id;
    (void)ds; (void)fmt; (void)boy;
    /* Biçim + PCM, 403000'ün yüklediği WAV dosyasından okunur */
    if (p2_bekleyen_wav == NULL)
        return P2_DSERR_GENERIC;
    id = snd_create_wav(p2_bekleyen_wav, p2_bekleyen_wav_boy);
    if (id < 0)
        return P2_DSERR_GENERIC;
    P2_SES_DSB(girdi) = id + 1;
    return 0;
}

/* 0x403550: 0..320 ölçeğini ses düzeyine/pana çevirir: (x * 1.5625 - 500) * 1.0 */
int32_t sub_403550(int32_t deger)
{
    return crt_ftol(((double)deger * DF64(0x4151a0) - DF64(0x4151a8)) * DF64(0x416068));
}

/* ------------------------------------------------------- bölüm düzenleyici */

/* 0x403570: bölüm düzenleyiciye giriş (kaynaklar, düğmeler, ilk bölüm) */
void sub_403570(void)
{
    sub_401000();
    sub_402710((DDSurf *)PSLOT(0x431fcc), 0);
    sub_402490((DDSurf *)PSLOT(0x431fcc), (const char *)DPTR(0x4163cc), 2, 0, 0);  /* mbbkgrnd.pcx */
    sub_40c080(0, 1, (const char *)DPTR(0x4163c0));   /* mball2.sbk */
    sub_40c080(1, 1, (const char *)DPTR(0x4163b4));   /* sfont.sbk */
    sub_40c080(2, 1, (const char *)DPTR(0x4163a4));   /* mainmenu.sbk */
    sub_40bd70(0);
    sub_40bd80(1);
    sub_401630((DDSurf *)PSLOT(0x4349b4));
    if (D32(0x417a04) == 0)
        sub_401640((DDSurf *)PSLOT(0x4349b0));
    else
        sub_401640((DDSurf *)PSLOT(0x4349ac));
    D32(0x42ca18) = 1;
    sub_40d520(0x17);
    D32(0x42ca54) = 0;
    sub_403ed0(0);
    sub_40aad0();
    sub_402770(1, 6, 0, 0xff, 1);
}

/* 0x403660: bölüm düzenleyici ekranını baştan çizer */
void sub_403660(void)
{
    DDRect r = { 0, 0, 0x280, 0x1e0 };

    sub_402710((DDSurf *)PSLOT(0x4349ac), 0);
    if (D32(0x417a04) == 0)
        sub_402710((DDSurf *)PSLOT(0x4349b0), 0);
    sub_402710((DDSurf *)PSLOT(0x4349b4), 0);
    p2_blt((DDSurf *)PSLOT(0x4349b4), &r, (DDSurf *)PSLOT(0x431fcc), &r, DDBLT_WAIT);
    sub_405a90(0);
    sub_403b60();
    sub_403bd0();
    p2_blt((DDSurf *)PSLOT(0x4349ac), &r, (DDSurf *)PSLOT(0x4349b4), &r, DDBLT_WAIT);
    if (D32(0x417a04) == 0)
        p2_blt((DDSurf *)PSLOT(0x4349b0), &r, (DDSurf *)PSLOT(0x4349b4), &r, DDBLT_WAIT);
}

/* 0x403750: bölüm düzenleyici karesi (imleç, tuğla koyma/silme, taş seçimi) */
void sub_403750(void)
{
    int32_t x, y, sx, sy;

    if (D32(0x417a04) != 0)
        sub_402240(1);
    sub_401430();

    x = D32(0x434970);
    y = D32(0x434978);
    D32(0x431fd8) = x;
    D32(0x431fdc) = y;
    if (x > 0x257) {
        x = 0x257;
        D32(0x431fd8) = x;
    }
    if (x < 8)
        D32(0x431fd8) = 8;
    if (y > 0x1bf)
        D32(0x431fdc) = 0x1bf;

    sub_40bd70(2);
    if (sub_40d590(D32(0x431fd8), D32(0x431fdc)) != 0)
        sub_401080(6, D32(0x431fd8), D32(0x431fdc));
    else
        sub_401080(4, D32(0x431fd8), D32(0x431fdc));
    sub_40bd70(0);
    if (D32(0x417a04) == 0)
        sub_401650();

    if (D32(0x434990) == 1) {
        x = D32(0x431fd8);
        y = D32(0x431fdc);
        if (x > 0x14 && x < 0x26c && y > 0x32 && y < 0x15e) {
            sx = (x - 0x14) / 30;
            sy = (y - 0x32) / 15;
            if (sx < 0) sx = 0;
            if (sx > 0x13) sx = 0x13;
            if (sy < 0) sy = 0;
            if (sy > 0x13) sy = 0x13;
            D8(0x42ca60 + sx + sy * 20) = D8(0x42ca18);
            sub_405ad0(sx, sy, 0);
            sub_403f00(D32(0x42ca54));
        } else if (sub_40d590(x, y) != 0) {
            D32(0x42ca18) = sub_40d590(D32(0x431fd8), D32(0x431fdc));
            sub_403bd0();
            sub_401350(0, 0, 0x27f, 0x31);   /* RECT değerle: {0, 0, 0x27f, 0x31} */
        }
        if (D32(0x434994) == 0)
            D32(0x434990) = 0;
    }

    if (D32(0x434990) == 2) {
        x = D32(0x431fd8);
        if (x > 0x14 && x < 0x26c) {
            y = D32(0x431fdc);
            if (y > 0x32 && y < 0x15e) {
                sx = (x - 0x14) / 30;
                sy = (y - 0x32) / 15;
                if (sx < 0) sx = 0;
                if (sx > 0x13) sx = 0x13;
                if (sy < 0) sy = 0;
                if (sy > 0x13) sy = 0x13;
                D8(0x42ca60 + sx + sy * 20) = 0;
                sub_405ad0(sx, sy, 0);
                sub_403f00(D32(0x42ca54));
            }
        }
        if (D32(0x434994) == 0)
            D32(0x434990) = 0;
    }
}

/* 0x403a00: düzenleyici tuşları: BKSP temizle, L yükle, N sonraki, P önceki, S kaydet */
void sub_403a00(int32_t tus)
{
    int32_t v = (int32_t)(int8_t)tus - 8;

    if ((uint32_t)v > 0x4b)
        return;
    switch (v) {
    case 0x08 - 8:      /* BKSP: tahtayı temizle */
        memset(DPTR(0x42ca60), 0, 0x64 * 4);
        sub_40aad0();
        break;
    case 'L' - 8:       /* default.bds yükle */
        sub_403d50((const char *)DPTR(0x4163dc));
        D32(0x42ca54) = 0;
        sub_403ed0(0);
        sub_40aad0();
        break;
    case 'N' - 8:       /* sonraki tahta */
        sub_403f00(D32(0x42ca54));
        D32(0x42ca54) = D32(0x42ca54) + 1;
        if (D32(0x42ca54) > 0x31)
            D32(0x42ca54) = 0x31;
        sub_403ed0(D32(0x42ca54));
        sub_40aad0();
        break;
    case 'P' - 8:       /* önceki tahta */
        sub_403f00(D32(0x42ca54));
        D32(0x42ca54) = D32(0x42ca54) - 1;
        if (D32(0x42ca54) < 0)
            D32(0x42ca54) = 0;
        sub_403ed0(D32(0x42ca54));
        sub_40aad0();
        break;
    case 'S' - 8:       /* default.bds kaydet */
        sub_403f00(D32(0x42ca54));
        sub_403d90((const char *)DPTR(0x4163dc));
        break;
    default:
        break;
    }
}

/* 0x403b60: düzenleyicinin taş paletini (22 taş) çizer ve tıklama bölgelerini kaydeder */
void sub_403b60(void)
{
    int32_t x = 0x14, y = 0x181, tas = 1;

    sub_40bd60((DDSurf *)PSLOT(0x4349b4));
    do {
        sub_40bdd0(sub_403dd0(tas), x, y);
        sub_40d550(tas, x, y, x + 0x1e, y + 0xf);
        x += 0x20;
        if (x > 0x118) {
            x = 0x14;
            y += 0x11;
        }
        tas++;
    } while (tas <= 0x16);
}

/* 0x403bd0: düzenleyici yardım/bilgi alanı (seçili taş, tahta no, tuş listesi) */
void sub_403bd0(void)
{
    char sayi[8];
    DDRect r;
    int32_t t;

    t = sub_403dd0(D32(0x42ca18));
    if (t != 0) {
        sub_40bdd0(t, 0x19, 5);
    } else {
        r.left = 0x19; r.top = 5; r.right = 0x37; r.bottom = 0x14;
        dds_bltfast((DDSurf *)PSLOT(0x434960), 0x19, 5, (DDSurf *)PSLOT(0x431fcc), &r, DDBLTFAST_WAIT);
    }
    r.left = 0x41; r.top = 5; r.right = 0x27f; r.bottom = 0x14;
    dds_bltfast((DDSurf *)PSLOT(0x434960), 0x41, 5, (DDSurf *)PSLOT(0x431fcc), &r, DDBLTFAST_WAIT);

    crt_itoa(D32(0x42ca54) + 1, sayi, 10);
    sub_40c6b0(0x4b, 0x11, (int32_t)strlen(sayi), sayi);
    sub_40c6b0(0x168, 0x17c, metin_uz(0x416470, 0x19), metin(0x416470));  /* N -- Next Board */
    sub_40c6b0(0x168, 0x186, metin_uz(0x416450, 0x1d), metin(0x416450));  /* P -- Previous Board */
    sub_40c6b0(0x168, 0x190, metin_uz(0x416438, 0x14), metin(0x416438));  /* BKSP -- Clear Board */
    sub_40c6b0(0x168, 0x19a, metin_uz(0x41641c, 0x1a), metin(0x41641c));  /* L -- Load Boards */
    sub_40c6b0(0x168, 0x1a4, metin_uz(0x416400, 0x1a), metin(0x416400));  /* S -- Save Boards */
    sub_40c6b0(0x168, 0x1ae, metin_uz(0x4163e8, 0x15), metin(0x4163e8));  /* CTRL -- Hold to Draw */
}

/* 0x403d50: bölüm dosyasını okur (50 tahta x 400 bayt -> 0x42cdf8) */
void sub_403d50(const char *ad)
{
    PSLOT(0x434964) = crt_fopen(ad, (const char *)DPTR(0x416060));   /* "rb" */
    if (PSLOT(0x434964) == NULL)
        return;
    if (boards_selected()[0]) memset(DPTR(0x42cdf8), 0, 0x4e20);   /* ek: paket 50 bölümden kısa olabilir */
    fread(DPTR(0x42cdf8), 1, 0x4e20, (FILE *)PSLOT(0x434964));
    fclose((FILE *)PSLOT(0x434964));
}

/* 0x403d90: bölüm dosyasını yazar */
void sub_403d90(const char *ad)
{
    PSLOT(0x434964) = crt_fopen(ad, (const char *)DPTR(0x41648c));   /* "wb" */
    if (PSLOT(0x434964) == NULL)
        return;
    fwrite(DPTR(0x42cdf8), 1, 0x4e20, (FILE *)PSLOT(0x434964));
    fclose((FILE *)PSLOT(0x434964));
}

/* 0x403dd0: düzenleyici taş numarasını (0..22) tuğla türüne çevirir */
int32_t sub_403dd0(int32_t tas)
{
    static const int32_t tablo[23] = {
        0, 3, 4, 5, 6, 7, 8, 0x13, 9, 0xa, 0xb, 0xc, 0xd, 0xe, 0xf, 0x10,
        0x11, 0x12, 0x38, 0x39, 0x3a, 0x3b, 0x3c
    };
    if ((uint32_t)tas > 0x16)
        return tas;
    return tablo[tas];
}

/* 0x403ed0: kayıtlı tahtayı (0x42cdf8 + n*400) düzenleme alanına (0x42ca60) kopyalar */
void sub_403ed0(int32_t bolum)
{
    memcpy(DPTR(0x42ca60), DPTR(0x42cdf8 + bolum * 400), 0x64 * 4);
}

/* 0x403f00: düzenleme alanını kayıtlı tahtaya geri yazar */
void sub_403f00(int32_t bolum)
{
    memcpy(DPTR(0x42cdf8 + bolum * 400), DPTR(0x42ca60), 0x64 * 4);
}

/* 0x403f30: düzenleyiciden çıkış (karart, ekranı temizle, sesleri sil, müziği kapat) */
void sub_403f30(int32_t etkin)
{
    if (etkin == 0)
        return;
    sub_402770(1, 6, 0, 0xff, 0);
    sub_402710((DDSurf *)PSLOT(0x4349ac), 0);
    sub_40bcc0();
    sub_402f90();
    sub_402200();
}

/* ------------------------------------------- C++ statik ilklendiriciler */

/* 0x403f70: -> 0x404100 */
void sub_403f70(void) { sub_404100(); }
/* 0x403f80: -> 0x4040e0 */
void sub_403f80(void) { sub_4040e0(); }
/* 0x403f90: -> 0x4040c0 */
void sub_403f90(void) { sub_4040c0(); }
/* 0x403fa0: -> 0x4040a0 */
void sub_403fa0(void) { sub_4040a0(); }
/* 0x403fb0: -> 0x404080: 0x431c38 nesnesini sıfırlar */
void sub_403fb0(void) { p2_sifirla16(0x431c38); }
/* 0x403fc0: -> 0x404060: 0x42cbf8 nesnesini sıfırlar */
void sub_403fc0(void) { p2_sifirla16(0x42cbf8); }
/* 0x403fd0: -> 0x404040: 0x431c98 nesnesini sıfırlar */
void sub_403fd0(void) { p2_sifirla16(0x431c98); }
/* 0x403fe0: -> 0x404020: 0x431c20 nesnesini sıfırlar */
void sub_403fe0(void) { p2_sifirla16(0x431c20); }
/* 0x403ff0: -> 0x404000: 0x42cdd8 nesnesini sıfırlar */
void sub_403ff0(void) { p2_sifirla16(0x42cdd8); }
/* 0x4040a0: 0x42ca40 nesnesini sıfırlar */
void sub_4040a0(void) { p2_sifirla16(0x42ca40); }
/* 0x4040c0: 0x431c50 nesnesini sıfırlar */
void sub_4040c0(void) { p2_sifirla16(0x431c50); }
/* 0x4040e0: 0x42ca28 nesnesini sıfırlar */
void sub_4040e0(void) { p2_sifirla16(0x42ca28); }
/* 0x404100: 0x42cdb8 nesnesini sıfırlar */
void sub_404100(void) { p2_sifirla16(0x42cdb8); }

/* 0x416004: _initterm tablosu (özgün sıra) */
void (*const p2_ilk_tablosu[9])(void) = {
    sub_403ff0, sub_403fe0, sub_403fd0, sub_403fc0, sub_403fb0,
    sub_403fa0, sub_403f90, sub_403f80, sub_403f70
};

void p2_ilklendir(void)
{
    for (int i = 0; i < 9; i++)
        if (p2_ilk_tablosu[i] != NULL)
            p2_ilk_tablosu[i]();
}

/* -------------------------------------------------------------- yükleme */

/* 0x404120: oyun kaynakları: arka plan, fontlar, bigbolt.pcx, tüm .wav sesleri */
void sub_404120(void)
{
    sub_402710((DDSurf *)PSLOT(0x431fcc), 0);
    sub_402490((DDSurf *)PSLOT(0x431fcc), (const char *)DPTR(0x4163cc), 2, 0, 0);  /* mbbkgrnd.pcx */
    sub_40c080(0, 1, (const char *)DPTR(0x4163c0));   /* mball2.sbk */
    sub_40bd70(0);
    sub_40c080(1, 0, (const char *)DPTR(0x4165f8));   /* thefont.sbk */
    sub_40bd80(1);
    D32(0x434944) = 1;
    D32(0x434948) = 0;
    sub_402710((DDSurf *)PSLOT(0x4349b4), 0);
    sub_402490((DDSurf *)PSLOT(0x4349b4), (const char *)DPTR(0x4165ec), 0, 0, 0);  /* bigbolt.pcx */
    sub_40bd70(2);
    sub_40be10(1, 0, 0, 0x9f, 0x1df);
    sub_40bd70(0);

    sub_403000(0x00, (const char *)DPTR(0x4165e0));   /* boing.wav */
    sub_403000(0x01, (const char *)DPTR(0x4165d4));   /* effect.wav */
    sub_403000(0x02, (const char *)DPTR(0x4165c8));   /* bang.wav */
    sub_403000(0x03, (const char *)DPTR(0x4165b8));   /* ao-laser.wav */
    sub_403000(0x04, (const char *)DPTR(0x4165a8));   /* bassdrum.wav */
    sub_403000(0x05, (const char *)DPTR(0x41659c));   /* byeball.wav */
    sub_403000(0x07, (const char *)DPTR(0x41658c));   /* wowpulse.wav */
    sub_403000(0x08, (const char *)DPTR(0x416580));   /* saucer.wav */
    sub_403000(0x09, (const char *)DPTR(0x416570));   /* orchestr.wav */
    sub_403000(0x0a, (const char *)DPTR(0x416564));   /* effect2.wav */
    sub_403000(0x0b, (const char *)DPTR(0x416554));   /* sweepdow.wav */
    sub_403000(0x0c, (const char *)DPTR(0x416548));   /* peow!.wav */
    sub_403000(0x0d, (const char *)DPTR(0x41653c));   /* fanfare.wav */
    sub_403000(0x0e, (const char *)DPTR(0x41652c));   /* padexplo.wav */
    sub_403000(0x0f, (const char *)DPTR(0x41651c));   /* ricochet.wav */
    sub_403000(0x10, (const char *)DPTR(0x41650c));   /* swordswi.wav */
    sub_403000(0x11, (const char *)DPTR(0x416500));   /* gunfire.wav */
    sub_403000(0x12, (const char *)DPTR(0x4164f4));   /* humm.wav */
    sub_403000(0x13, (const char *)DPTR(0x4164e8));   /* glass.wav */
    sub_403000(0x14, (const char *)DPTR(0x4164d8));   /* orchblas.wav */
    sub_403000(0x15, (const char *)DPTR(0x4164cc));   /* voltage.wav */
    sub_403000(0x16, (const char *)DPTR(0x4164bc));   /* thudclap.wav */
    sub_403000(0x1e, (const char *)DPTR(0x4164b0));   /* tank.wav */
    sub_403000(0x1f, (const char *)DPTR(0x4164a0));   /* xplosht1.wav */
    sub_403000(0x20, (const char *)DPTR(0x416490));   /* xploshor.wav */

    D32(0x431c74) = 0;
    D32(0x431c7c) = 0x3b9ac9ff;
    D32(0x431cbc) = 0;
    D32(0x431ca8) = 3;
    D32(0x431c64) = 0;
    D32(0x42ca50) = 0;
    D32(0x42ca54) = 0;
    ek_devam_uygula();      /* ek: açılış ekranında "devam et" seçildiyse bölüm/skor/can kayıttan */
    sub_405a70();
    sub_408a00();
    sub_401000();
    sub_401630((DDSurf *)PSLOT(0x4349b4));
    if (D32(0x417a04) != 0)
        sub_401640((DDSurf *)PSLOT(0x4349ac));
    else
        sub_401640((DDSurf *)PSLOT(0x4349b0));
}

/* 0x4043d0: PAUSED ekranını çizer */
void sub_4043d0(void)
{
    DDRect r = { 0, 0, 0x280, 0x1e0 };

    sub_402710((DDSurf *)PSLOT(0x4349ac), 0);
    sub_402710((DDSurf *)PSLOT(0x4349b4), 0);
    p2_blt((DDSurf *)PSLOT(0x4349b4), &r, (DDSurf *)PSLOT(0x431fcc), &r, DDBLT_WAIT);
    sub_408770();
    sub_405a90(0);
    if (D32(0x431c74) == 1)
        sub_40c720(0x140, 0xf0, metin_uz(0x416604, 6), metin(0x416604));   /* PAUSED */
    p2_blt((DDSurf *)PSLOT(0x4349ac), &r, (DDSurf *)PSLOT(0x4349b4), &r, DDBLT_WAIT);
    if (D32(0x4179fc) > 0 && D32(0x417a04) == 0)
        p2_blt((DDSurf *)PSLOT(0x4349b0), &r, (DDSurf *)PSLOT(0x4349b4), &r, DDBLT_WAIT);
}
