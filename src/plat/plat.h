/*
 * DX-Ball recomp: platform katmanı.
 *
 * Özgün oyun Windows 95, DirectDraw (640x480, 8 bit paletli), DirectSound ve
 * WINMM MIDI akışı kullanıyordu. Bu katman, çevrilen oyun kodunun aynı
 * anlamlarla çağırabileceği taşınabilir bir karşılık sunar:
 *
 *   - DDSurf: 8 bitlik yüzey; Blt / BltFast / renk anahtarı (DirectDraw kuralları)
 *   - palet: 256 girdi, PALETTEENTRY düzeninde (r, g, b, bayrak)
 *   - ses: DirectSound ikincil tamponu gibi davranan kanallar
 *   - müzik: .MDS (RIFF MIDS) dosyalarını çalan MIDI çalar
 *   - giriş: Windows sanal tuş kodları (VK_*) ve 640x480 uzayında fare
 *   - dosya: oyun klasöründe büyük/küçük harf duyarsız açma
 */
#ifndef DXB_PLAT_H
#define DXB_PLAT_H

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PLAT_W 640
#define PLAT_H 480

/* ---------------------------------------------------------------- yüzeyler */

typedef struct DDRect { int32_t left, top, right, bottom; } DDRect; /* Win32 RECT düzeni */

typedef struct DDSurf {
    int w, h, pitch;
    uint8_t *px;
    int has_ck;      /* kaynak renk anahtarı tanımlı mı */
    uint8_t ck;      /* anahtar renk dizini */
} DDSurf;

/* DirectDraw bayrak değerleri (ddraw.h ile aynı) */
#define DDBLT_COLORFILL        0x00000400
#define DDBLT_KEYSRC           0x00008000
#define DDBLT_WAIT             0x01000000
#define DDBLTFAST_NOCOLORKEY   0x00000000
#define DDBLTFAST_SRCCOLORKEY  0x00000001
#define DDBLTFAST_DESTCOLORKEY 0x00000002
#define DDBLTFAST_WAIT         0x00000010

#define DD_OK                0
#define DDERR_INVALIDRECT    (-1)

DDSurf *dds_create(int w, int h);
void    dds_free(DDSurf *s);
void    dds_set_colorkey(DDSurf *s, int index);      /* -1: anahtarı kaldır */
/* IDirectDrawSurface::Blt. drect/srect NULL ise tüm yüzey. Boyutlar farklıysa
 * en yakın komşu ile ölçekler. DDBLT_COLORFILL ile src yok sayılır, fill rengi kullanılır.
 * Dikdörtgen yüzey dışına taşarsa DirectDraw gibi hiçbir şey çizmez (clip yok). */
int dds_blt(DDSurf *dst, const DDRect *drect, DDSurf *src, const DDRect *srect,
            uint32_t flags, uint8_t fill);
/* IDirectDrawSurface::BltFast: ölçeksiz kopya, (x,y) hedef sol-üst köşe. */
int dds_bltfast(DDSurf *dst, int x, int y, DDSurf *src, const DDRect *srect, uint32_t flags);
/* Pencere kipindeki clipper'ın karşılığı: taşan kısmı kırpar. */
int dds_blt_clipped(DDSurf *dst, const DDRect *drect, DDSurf *src, const DDRect *srect, uint32_t flags);

/* ------------------------------------------------------------ görüntü/palet */

int  plat_init(const char *title, int fullscreen);
void plat_shutdown(void);
DDSurf *plat_screen(void);                 /* 640x480 birincil yüzey */
/* IDirectDrawPalette::SetEntries: girdi = 4 bayt (r,g,b,bayrak) x count */
void plat_set_palette(int first, int count, const uint8_t *entries);
void plat_get_palette(int first, int count, uint8_t *entries);
void plat_present(void);                   /* Flip / ekrana kopyala */
void plat_present_rgb(const uint32_t *px); /* hazır 640x480 XRGB çerçeveyi bas (oyun dışı ekranlar) */
void plat_set_fullscreen(int tam);
int  plat_is_fullscreen(void);
void plat_toggle_fullscreen(void);
/* Kaplama: ov'un 0 olmayan pikselleri (aynı paletle) ekranın üstüne bindirilir; karart
 * dikdörtgenindeki oyun pikselleri yarı parlaklıkta gösterilir. ov NULL: kapalı. */
void plat_set_overlay(DDSurf *ov, const DDRect *karart);
/* Kaplamada bu dikdörtgendeki pikseller parlaklıkları korunarak altın tonuna çevrilir (NULL: yok) */
void plat_set_overlay_vurgu(const DDRect *r);
/* 32 bit kaplama (640x480 ARGB, alfa ile karıştırılır); NULL: kapalı. 8 bitlik kaplamanın üstüne gelir. */
void plat_set_overlay32(const uint32_t *argb);
/* Fare imleci (ok): göster/gizle; plat_get_cursor konumunda, her şeyin üstünde çizilir */
void plat_imlec_goster(int goster);
/* Geniş ekranda 4:3 görüntünün iki yanı: 0 siyah, 1 renk bantları, 2 yansıma */
enum { YAN_KAPALI = 0, YAN_BANTLAR = 1, YAN_YANSIMA = 2 };
void plat_set_yan_sus(int kip);
/* CRT görünümü: tarama çizgileri (0 kapalı, 1 açık) */
void plat_set_crt(int acik);
int  plat_yan_sus(void);
void plat_debug_screenshot(const char *bmp_path);   /* sıradaki plat_present karesini kaydet */

/* ------------------------------------------------------------------- giriş */

enum {
    PEV_NONE = 0, PEV_QUIT, PEV_KEYDOWN, PEV_KEYUP,
    PEV_MOUSEDOWN, PEV_MOUSEUP, PEV_ACTIVATE
};
typedef struct PlatEvent {
    int type;
    int key;      /* VK_* kodu (KEYDOWN/KEYUP) */
    int button;   /* 1 sol, 2 sağ, 3 orta (MOUSEDOWN/UP) */
    int active;   /* ACTIVATE: 1 etkin, 0 pasif */
    int repeat;   /* tuş tekrarı mı */
} PlatEvent;

int  plat_poll_event(PlatEvent *ev);       /* 1: olay var */
void plat_get_cursor(int *x, int *y);      /* GetCursorPos (640x480 uzayında) */
void plat_set_cursor(int x, int y);        /* SetCursorPos */
int  plat_key_down(int vk);                /* GetAsyncKeyState benzeri */

/* Windows sanal tuş kodları (oyun kodunda kullanılanlar) */
#define VK_BACK    0x08
#define VK_TAB     0x09
#define VK_RETURN  0x0D
#define VK_SHIFT   0x10
#define VK_CONTROL 0x11
#define VK_MENU    0x12
#define VK_PAUSE   0x13
#define VK_ESCAPE  0x1B
#define VK_SPACE   0x20
#define VK_PRIOR   0x21
#define VK_NEXT    0x22
#define VK_END     0x23
#define VK_HOME    0x24
#define VK_LEFT    0x25
#define VK_UP      0x26
#define VK_RIGHT   0x27
#define VK_DOWN    0x28
#define VK_INSERT  0x2D
#define VK_DELETE  0x2E
#define VK_F1      0x70
#define VK_F12     0x7B
/* Türkçe klavye harfleri için oyuna özel tuş kodları (Windows'ta kullanılmayan OEM aralığı) */
#define VK_TR_C    0xE1   /* ç */
#define VK_TR_G    0xE2   /* ğ */
#define VK_TR_I    0xE3   /* ı */
#define VK_TR_O    0xE4   /* ö */
#define VK_TR_S    0xE5   /* ş */
#define VK_TR_U    0xE6   /* ü */
/* Called before every presented frame (not on the settings screen). */
void plat_set_frame_hook(void (*f)(void));
/* Light map: w x h points of r,g,b over the 640x480 picture, 256 = unchanged; NULL: off.
 * The map is read while presenting, so it must stay valid. */
void plat_set_light_map(const uint16_t *rgb, int w, int h);
/* F9 saves the plain game picture (no side art, no CRT, no arrow) as a PNG in this folder. */
void plat_set_screenshot_dir(const char *dir);
int  plat_klavye_turkce_q(void);           /* 1: Türkçe Q düzeni (I tuşu ı yazar) */

/* ---------------------------------------------------------------- zaman */

uint32_t plat_ticks_ms(void);              /* timeGetTime */
uint64_t plat_perf_counter(void);          /* QueryPerformanceCounter */
uint64_t plat_perf_freq(void);             /* QueryPerformanceFrequency */
void     plat_sleep_ms(uint32_t ms);

/* ---------------------------------------------------------------- dosyalar */

const char *plat_base_path(void);
int  plat_klasor_sec(char *yol, size_t n);        /* klasör seçme penceresi; 0: vazgeçildi */
int  plat_mesaj(const char *baslik, const char *metin, int hata);   /* Tamam=1 / Vazgeç=0 */            /* programın klasörü, sonunda ayırıcıyla */
void  plat_set_data_dir(const char *dir);
const char *plat_data_dir(void);
FILE *plat_fopen(const char *name, const char *mode);   /* harf duyarsız; okumada önce katman */
/* Çeviri katmanı: okunan dosyalar önce bu klasörde aranır (boş: kapalı) */
void  plat_set_overlay_dir(const char *dir);
const char *plat_overlay_dir(void);
FILE *plat_fopen_katman(const char *name, const char *mode);   /* yalnız katmanda arar */
FILE *plat_fopen_dizin(const char *dir, const char *name, const char *mode); /* verilen klasörde, harf duyarsız */
void *plat_load_file(const char *name, size_t *size);   /* free() ile bırakılır */
/* Kayıt dosyaları (score.dat gibi) için yazılabilir klasör */
FILE *plat_fopen_save(const char *name, const char *mode);
void  plat_save_sil(const char *name);                  /* kayıt klasöründeki dosyayı siler */
void plat_save_tasi(const char *eski, const char *yeni);   /* kayıt dosyasını yeniden adlandır (yeni yoksa) */
void plat_set_kayit_dizini(const char *dizin);         /* kayıt klasörünü ayarla (RecompLauncher {data}) */
const char *plat_kayit_dizini(void);                    /* kayıt klasörü, sonunda ayırıcıyla (yoksa NULL) */

/* ------------------------------------------------------------- ses (DSound) */

#define DSBSTATUS_PLAYING 0x1
#define DSBSTATUS_LOOPING 0x4
#define DSBPLAY_LOOPING   0x1

int  snd_init(void);
void snd_tv_filtresi(int acik);            /* eski TV hoparlörü (efektler + yazılım sentezleyici müziği) */
void snd_ana_duzey(int duzey);             /* tüm efektler: 0 (sessiz) .. 10 (özgün) */
void snd_shutdown(void);
/* WAV dosyasından tampon; dönen değer kanal kimliği (>=0), hata -1 */
int  snd_create_wav(const void *data, size_t size);
int  snd_duplicate(int id);                /* IDirectSound::DuplicateSoundBuffer */
void snd_release(int id);
void snd_play(int id, uint32_t flags);     /* çalıyorsa baştan başlatmaz (DSound kuralı) */
void snd_stop(int id);
void snd_set_position(int id, uint32_t byte_pos);
void snd_set_frequency(int id, uint32_t hz); /* 0: özgün hız */
void snd_set_volume(int id, int32_t vol);  /* yüzde-desibel, -10000..0 */
void snd_set_pan(int id, int32_t pan);     /* -10000 (sol) .. 10000 (sağ) */
uint32_t snd_status(int id);

/* ------------------------------------------------------------ müzik (.MDS) */

int  mus_play(const void *mds, size_t size, int loop); /* 0: başarılı */
void mus_stop(void);
void mus_pause(int paused);
int  mus_playing(void);
void mus_duzey(int duzey);
/* Yazılım sentezleyici (TinySoundFont + SoundFont). yazilim=0: sistemin MIDI sentezleyicisi.
 * Müzik başlamadan önce çağrılmalı. 0: tamam, <0: ses bankası yüklenemedi. */
int  mus_sentezleyici(int yazilim, const char *sf2_yolu);
int  mus_yazilim_acik(void);
void mus_render_ekle(float *stereo, int kare);   /* karıştırıcı çağırır */                 /* müzik: 0 (sessiz) .. 10 (özgün); nota şiddetleri ölçeklenir */
int  mus_debug_parse(const void *mds, size_t size, uint32_t *ticks, uint32_t *tempo_events); /* olay sayısı, -1 hata */

#ifdef __cplusplus
}
#endif
#endif
