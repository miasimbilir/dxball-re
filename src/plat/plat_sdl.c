/* Platform katmanı: pencere, görüntü, giriş, zaman, dosyalar (SDL3). */
#include "plat.h"
#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>

static SDL_Window   *g_win;
static SDL_Renderer *g_ren;
static SDL_Texture  *g_tex;       /* 640x480, paletten çevrilmiş */
static SDL_Texture  *g_up;        /* tam sayı katı büyütülmüş ara doku */
static SDL_Texture  *g_bant;      /* yan süs: 1 x yükseklik renk bandı dokusu */
static int           g_bant_h;
static int           g_bant_yeni;     /* doku yeni yaratıldı: içeriği üretilmeli */
static SDL_Texture  *g_mini;      /* yan süs: yansıma için küçültülmüş kopya */
static int           g_yan = 1;   /* YAN_BANTLAR */
static int           g_crt;       /* eski TV görünümü */
static SDL_Texture  *g_glow;      /* CRT parlaması: küçük, bulanık kopya */
static SDL_Texture  *g_vin;       /* CRT kenar kararması */
static void yan_bantlar(int ow, int oh, const SDL_FRect *oyun);
static void yan_yansima(int ow, int oh);
static void crt_ciz(const SDL_FRect *dst);
static int           g_up_k;
static DDSurf       *g_screen;
static uint8_t       g_pal[256][4];
static uint32_t      g_lut[256];
static float         g_cx = PLAT_W / 2, g_cy = PLAT_H / 2;
static int           g_focus = 1;
static uint8_t       g_keys[256];
static char          g_data[1024] = ".";
static char          g_katman[1024];   /* çeviri katmanı (ör. ceviri/veri): önce burada aranır */
static char         *g_save;
static void kayit_dizini_hazirla(void);
static DDSurf       *g_ov;            /* kaplama (Esc menüsü vb.) */
static DDRect        g_ov_kar;
static DDRect        g_ov_vur;          /* altın vurgu dikdörtgeni */
static int           g_imlec;           /* ok imleci görünür mü */
static const uint32_t *g_rgb;
static const uint32_t *g_ov32;          /* 32 bit ARGB kaplama */           /* doluysa plat_present bunu basar (plat_present_rgb) */

/* Ok imleci: '#' siyah kenar, 'o' beyaz dolgu */
static const char *IMLEC[] = {
    "#", "##", "#o#", "#oo#", "#ooo#", "#oooo#", "#ooooo#", "#oooooo#", "#ooooooo#",
    "#oooooooo#", "#ooooo#####", "#oo#oo#", "#o# #oo#", "##  #oo#", "#    #oo#", "     #oo#", "      ##",
};
static int           g_shot_wanted;  /* F9: save the next frame */
void plat_imlec_goster(int goster) { g_imlec = goster; }
static int           g_pace60;       /* 1: sunumu zamanlayıcıyla 60 Hz'e sabitle */
static uint64_t      g_next_ns;
static int           g_oto;          /* DXB_OTO: gizli pencere, fare yakalanmaz (otomatik sınama) */
static char          g_shot[1024];   /* doluysa sıradaki karenin görüntüsü buraya kaydedilir */

void plat_debug_screenshot(const char *path) { SDL_strlcpy(g_shot, path, sizeof g_shot); }

/* Otomatik sınama yardımcıları (yalnız ortam değişkenleriyle etkin):
 *   DXB_KAYIT=klasör   her DXB_KAYIT_ARALIK ms'de (varsayılan 1000) bir kareyi BMP olarak kaydeder
 *   DXB_SURE=ms        bu süre dolunca PEV_QUIT üretir
 *   DXB_GIRDI="ms:olay;ms:olay"  olay: L/l sol tuş bas/bırak, R/r sağ, K<hex> tuş bas, U<hex> bırak,
 *                       M<x>,<y> imleci taşı */
static uint32_t g_kayit_son, g_kayit_no;
static const char *g_girdi_p;
static void kayit_kontrol(void)
{
    const char *dir = SDL_getenv("DXB_KAYIT");
    if (!dir) return;
    const char *ar = SDL_getenv("DXB_KAYIT_ARALIK");
    uint32_t aralik = ar ? (uint32_t)SDL_atoi(ar) : 1000, t = (uint32_t)SDL_GetTicks();
    if (g_kayit_no == 0 || t - g_kayit_son >= aralik) {
        SDL_snprintf(g_shot, sizeof g_shot, "%s/kare_%05u.bmp", dir, t);
        g_kayit_son = t; g_kayit_no++;
    }
}
static int sahte_girdi(PlatEvent *ev)
{
    const char *sure = SDL_getenv("DXB_SURE");
    if (sure && SDL_GetTicks() >= (Uint64)SDL_atoi(sure)) { ev->type = PEV_QUIT; return 1; }
    if (!g_girdi_p) { g_girdi_p = SDL_getenv("DXB_GIRDI"); if (!g_girdi_p) return 0; }
    if (!*g_girdi_p) return 0;
    char *son; long ms = SDL_strtol(g_girdi_p, &son, 10);
    if (*son != ':' || SDL_GetTicks() < (Uint64)ms) return 0;
    const char *o = son + 1; char c = *o++;
    memset(ev, 0, sizeof *ev);
    switch (c) {
    case 'L': ev->type = PEV_MOUSEDOWN; ev->button = 1; break;
    case 'l': ev->type = PEV_MOUSEUP; ev->button = 1; break;
    case 'R': ev->type = PEV_MOUSEDOWN; ev->button = 2; break;
    case 'r': ev->type = PEV_MOUSEUP; ev->button = 2; break;
    case 'K': ev->type = PEV_KEYDOWN; ev->key = (int)SDL_strtol(o, NULL, 16); g_keys[ev->key & 255] = 1; break;
    case 'S': g_shot_wanted = 1; break;   /* like F9 */
    case 'U': ev->type = PEV_KEYUP; ev->key = (int)SDL_strtol(o, NULL, 16); g_keys[ev->key & 255] = 0; break;
    case 'M': { char *e2; g_cx = (float)SDL_strtol(o, &e2, 10); g_cy = (float)SDL_strtol(e2 + 1, NULL, 10); break; }
    }
    const char *n = SDL_strchr(o, ';');
    g_girdi_p = n ? n + 1 : o + SDL_strlen(o);
    return ev->type != PEV_NONE;
}

/* ------------------------------------------------------------ başlatma */

int plat_init(const char *title, int fullscreen)
{
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS)) {
        SDL_Log("SDL_Init: %s", SDL_GetError());
        return -1;
    }
    SDL_WindowFlags fl = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    g_oto = SDL_getenv("DXB_OTO") != NULL;
    if (g_oto && !SDL_getenv("DXB_GORUNUR")) fl |= SDL_WINDOW_HIDDEN;
    else if (fullscreen) fl |= SDL_WINDOW_FULLSCREEN;
    int pw = PLAT_W * 2, ph = PLAT_H * 2;
    { const char *pb = SDL_getenv("DXB_PENCERE"); if (pb) SDL_sscanf(pb, "%dx%d", &pw, &ph); }
    { const char *ys = SDL_getenv("DXB_YAN"); if (ys) g_yan = SDL_atoi(ys); }
    { const char *cs = SDL_getenv("DXB_CRT"); if (cs) g_crt = SDL_atoi(cs); }
    if (!SDL_CreateWindowAndRenderer(title, pw, ph, fl, &g_win, &g_ren)) {
        SDL_Log("pencere: %s", SDL_GetError());
        return -1;
    }
    /* Özgün oyun her dikey taramada bir kare ilerler ve 60 Hz monitör varsayar
     * ("REFRESH RATE ABOVE 60" uyarısı). Ekran ~60 Hz ise vsync yeter; değilse
     * (144 Hz gibi) sunum zamanlayıcıyla tam 60 Hz'e sabitlenir. */
    {
        const SDL_DisplayMode *dm = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(g_win));
        float hz = dm ? dm->refresh_rate : 0.f;
        g_pace60 = !(hz >= 59.f && hz <= 61.f);
        SDL_SetRenderVSync(g_ren, g_pace60 ? 0 : 1);
    }
    g_tex = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, PLAT_W, PLAT_H);
    SDL_SetTextureScaleMode(g_tex, SDL_SCALEMODE_NEAREST);
    g_screen = dds_create(PLAT_W, PLAT_H);
    for (int i = 0; i < 256; i++) { g_pal[i][0] = g_pal[i][1] = g_pal[i][2] = (uint8_t)i; g_lut[i] = 0xff000000u | i * 0x010101u; }
    if (!g_oto) SDL_SetWindowRelativeMouseMode(g_win, true);
    kayit_dizini_hazirla();
    snd_init();
    return 0;
}

void plat_shutdown(void)
{
    mus_stop();
    snd_shutdown();
    dds_free(g_screen); g_screen = NULL;
    if (g_up) SDL_DestroyTexture(g_up);
    if (g_tex) SDL_DestroyTexture(g_tex);
    if (g_ren) SDL_DestroyRenderer(g_ren);
    if (g_win) SDL_DestroyWindow(g_win);
    SDL_free(g_save);
    SDL_Quit();
}

DDSurf *plat_screen(void) { return g_screen; }

/* -------------------------------------------------------------- palet */

void plat_set_palette(int first, int count, const uint8_t *e)
{
    for (int i = 0; i < count && first + i < 256; i++) {
        int k = first + i;
        memcpy(g_pal[k], e + 4 * i, 4);
        g_lut[k] = 0xff000000u | ((uint32_t)e[4 * i] << 16) | ((uint32_t)e[4 * i + 1] << 8) | e[4 * i + 2];
    }
}

void plat_get_palette(int first, int count, uint8_t *e)
{
    for (int i = 0; i < count && first + i < 256; i++) memcpy(e + 4 * i, g_pal[first + i], 4);
}

/* -------------------------------------------------------------- sunum */

/* Pencereye sığan 4:3 alan (piksel cinsinden) */
static SDL_FRect fit_rect(int ow, int oh)
{
    float s = SDL_min((float)ow / PLAT_W, (float)oh / PLAT_H);
    SDL_FRect r = { (ow - PLAT_W * s) / 2, (oh - PLAT_H * s) / 2, PLAT_W * s, PLAT_H * s };
    return r;
}

void plat_set_overlay(DDSurf *ov, const DDRect *karart)
{
    g_ov = ov;
    if (karart) g_ov_kar = *karart; else memset(&g_ov_kar, 0, sizeof g_ov_kar);
}

void plat_set_overlay_vurgu(const DDRect *r)
{
    if (r) g_ov_vur = *r; else memset(&g_ov_vur, 0, sizeof g_ov_vur);
}

static uint32_t altin(uint32_t c)
{
    uint32_t r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
    uint32_t m = r > g ? (r > b ? r : b) : (g > b ? g : b);
    return 0xff000000u | (m << 16) | ((m * 200 / 255) << 8) | (m * 60 / 255);
}

static void        (*g_hook)(void);
static const uint16_t *g_light;
static int           g_light_w, g_light_h;
static uint32_t      g_frame[PLAT_W * PLAT_H];
static char          g_shot_dir[1024];

void plat_set_frame_hook(void (*f)(void)) { g_hook = f; }
void plat_set_light_map(const uint16_t *rgb, int w, int h) { g_light = rgb; g_light_w = w; g_light_h = h; }
void plat_set_screenshot_dir(const char *dir) { SDL_strlcpy(g_shot_dir, dir ? dir : "", sizeof g_shot_dir); }

/* Multiplies the frame by the light map, smoothly interpolated between its points. */
static void apply_light(void)
{
    const int cw = PLAT_W / g_light_w, ch = PLAT_H / g_light_h;
    static int row[PLAT_W][3];
    for (int y = 0; y < PLAT_H; y++) {
        int fy = (2 * y + 1 - ch) * 128 / ch;                 /* position between rows, 256 = one row */
        if (fy < 0) fy = 0;
        int y0 = fy >> 8, wy = fy & 255, y1 = y0 + 1 < g_light_h ? y0 + 1 : y0;
        const uint16_t *a = g_light + (size_t)y0 * g_light_w * 3, *b = g_light + (size_t)y1 * g_light_w * 3;
        for (int x = 0; x < g_light_w; x++)
            for (int c = 0; c < 3; c++) row[x][c] = (a[x * 3 + c] * (256 - wy) + b[x * 3 + c] * wy) >> 8;
        uint32_t *d = g_frame + (size_t)y * PLAT_W;
        for (int x = 0; x < PLAT_W; x++) {
            int fx = (2 * x + 1 - cw) * 128 / cw;
            if (fx < 0) fx = 0;
            int x0 = fx >> 8, wx = fx & 255, x1 = x0 + 1 < g_light_w ? x0 + 1 : x0;
            uint32_t out = 0xff000000u;
            for (int c = 0; c < 3; c++) {
                int sh = 16 - 8 * c, k = (row[x0][c] * (256 - wx) + row[x1][c] * wx) >> 8;
                int v = (int)((d[x] >> sh) & 255) * k >> 8;
                out |= (uint32_t)(v > 255 ? 255 : v) << sh;
            }
            d[x] = out;
        }
    }
}

/* F9: the frame at twice its size, pixel for pixel */
static void save_screenshot(void)
{
    char path[1200];
    SDL_Time now; SDL_DateTime t;
    if (!g_shot_dir[0] || !SDL_CreateDirectory(g_shot_dir) || !SDL_GetCurrentTime(&now) || !SDL_TimeToDateTime(now, &t, true)) return;
    SDL_snprintf(path, sizeof path, "%s/DX-Ball-RE-%04d%02d%02d-%02d%02d%02d-%03d.png", g_shot_dir,
                 t.year, t.month, t.day, t.hour, t.minute, t.second, t.nanosecond / 1000000);
    SDL_Surface *s = SDL_CreateSurfaceFrom(PLAT_W, PLAT_H, SDL_PIXELFORMAT_XRGB8888, g_frame, PLAT_W * 4);
    SDL_Surface *big = s ? SDL_ScaleSurface(s, PLAT_W * 2, PLAT_H * 2, SDL_SCALEMODE_NEAREST) : NULL;
    if (!big || !SDL_SavePNG(big, path)) SDL_Log("screenshot: %s", SDL_GetError());
    SDL_DestroySurface(big); SDL_DestroySurface(s);
}

void plat_present(void)
{
    void *p; int pitch;
    kayit_kontrol();
    if (g_hook && !g_rgb) g_hook();
    if (SDL_getenv("DXB_FPS")) {   /* saniyedeki sunum sayısını yazar */
        static uint64_t t0; static int n;
        uint64_t t = SDL_GetTicks(); n++;
        if (!t0) t0 = t;
        if (t - t0 >= 1000) { fprintf(stderr, "[fps %llu] %d\n", (unsigned long long)t, n); n = 0; t0 = t; }
    }
    p = g_frame; pitch = PLAT_W * 4;
    {
        for (int y = 0; y < PLAT_H && g_rgb; y++)
            memcpy((uint8_t *)p + (size_t)y * pitch, g_rgb + (size_t)y * PLAT_W, PLAT_W * 4);
        for (int y = 0; y < PLAT_H && !g_rgb; y++) {
            uint32_t *d = (uint32_t *)((uint8_t *)p + (size_t)y * pitch);
            const uint8_t *s = g_screen->px + (size_t)y * g_screen->pitch;
            if (!g_ov) {
                for (int x = 0; x < PLAT_W; x++) d[x] = g_lut[s[x]];
                continue;
            }
            const uint8_t *o = g_ov->px + (size_t)y * g_ov->pitch;
            int kar = y >= g_ov_kar.top && y < g_ov_kar.bottom;
            int vur = y >= g_ov_vur.top && y < g_ov_vur.bottom;
            for (int x = 0; x < PLAT_W; x++) {
                if (o[x]) d[x] = (vur && x >= g_ov_vur.left && x < g_ov_vur.right) ? altin(g_lut[o[x]]) : g_lut[o[x]];
                else if (kar && x >= g_ov_kar.left && x < g_ov_kar.right) d[x] = 0xff000000u | ((g_lut[s[x]] >> 2) & 0x3f3f3f);
                else d[x] = g_lut[s[x]];
            }
        }
        if (g_light && !g_rgb) apply_light();
        if (g_ov32 && !g_rgb) {
            for (int y = 0; y < PLAT_H; y++) {
                uint32_t *d = (uint32_t *)((uint8_t *)p + (size_t)y * pitch);
                const uint32_t *o = g_ov32 + (size_t)y * PLAT_W;
                for (int x = 0; x < PLAT_W; x++) {
                    uint32_t a = o[x] >> 24;
                    if (!a) continue;
                    if (a == 255) { d[x] = o[x]; continue; }
                    uint32_t s0 = o[x], d0 = d[x], na = 255 - a;
                    uint32_t r = (((s0 >> 16) & 255) * a + ((d0 >> 16) & 255) * na) / 255;
                    uint32_t g = (((s0 >> 8) & 255) * a + ((d0 >> 8) & 255) * na) / 255;
                    uint32_t b = ((s0 & 255) * a + (d0 & 255) * na) / 255;
                    d[x] = 0xff000000u | r << 16 | g << 8 | b;
                }
            }
        }
        if (g_shot_wanted) { g_shot_wanted = 0; save_screenshot(); }
        if (g_imlec) {
            int cx = (int)g_cx, cy = (int)g_cy;
            for (int yy = 0; yy < (int)(sizeof IMLEC / sizeof IMLEC[0]); yy++)
                for (int xx = 0; IMLEC[yy][xx]; xx++) {
                    int X = cx + xx, Y = cy + yy;
                    if (X >= PLAT_W || Y >= PLAT_H || IMLEC[yy][xx] == ' ') continue;
                    ((uint32_t *)((uint8_t *)p + (size_t)Y * pitch))[X] = IMLEC[yy][xx] == '#' ? 0xff000000u : 0xffffffffu;
                }
        }
        SDL_UpdateTexture(g_tex, NULL, g_frame, PLAT_W * 4);
    }
    int ow, oh;
    SDL_GetCurrentRenderOutputSize(g_ren, &ow, &oh);
    SDL_FRect dst = fit_rect(ow, oh);
    /* Keskin büyütme: önce tam sayı katına en yakın komşuyla, sonra yumuşak küçültme. */
    int k = (int)SDL_ceilf(dst.w / PLAT_W);
    if (k < 1) k = 1;
    if (g_crt && k < 2) k = 2;              /* tarama çizgisi için en az 2 kat */
    if (k != g_up_k) {
        if (g_up) SDL_DestroyTexture(g_up);
        g_up = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_TARGET, PLAT_W * k, PLAT_H * k);
        SDL_SetTextureScaleMode(g_up, SDL_SCALEMODE_LINEAR);
        g_up_k = k;
    }
    SDL_SetRenderTarget(g_ren, g_up);
    SDL_RenderTexture(g_ren, g_tex, NULL, NULL);
    if (g_crt) {
        /* CRT: her kaynak satırının alt kısmını karart (k=2'de 1, k>=3'te k/3 piksel) */
        static SDL_FRect satir[PLAT_H];
        float kal = (float)(k >= 3 ? k / 3 : 1);
        for (int y = 0; y < PLAT_H; y++) { satir[y].x = 0; satir[y].y = (float)(y * k + k) - kal; satir[y].w = (float)(PLAT_W * k); satir[y].h = kal; }
        SDL_SetRenderDrawBlendMode(g_ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(g_ren, 0, 0, 0, k == 2 ? 110 : 140);
        SDL_RenderFillRects(g_ren, satir, PLAT_H);
        if (k >= 3) {
            /* fosfor maskesi: her 3 sütundan biri kırmızı, biri yeşil, biri mavi ağırlıklı */
            static SDL_FRect sut[PLAT_W * 4];
            static const uint8_t mr[3][3] = { {255, 185, 185}, {185, 255, 185}, {185, 185, 255} };
            SDL_SetRenderDrawBlendMode(g_ren, SDL_BLENDMODE_MOD);
            for (int c = 0; c < 3; c++) {
                int n = 0;
                for (int x = c; x < PLAT_W * k && n < PLAT_W * 4; x += 3) { sut[n].x = (float)x; sut[n].y = 0; sut[n].w = 1; sut[n].h = (float)(PLAT_H * k); n++; }
                SDL_SetRenderDrawColor(g_ren, mr[c][0], mr[c][1], mr[c][2], 255);
                SDL_RenderFillRects(g_ren, sut, n);
            }
        }
        SDL_SetRenderDrawBlendMode(g_ren, SDL_BLENDMODE_NONE);
    }
    if (g_crt) {
        /* parlama için küçük, yumuşak kopya */
        if (!g_glow) {
            g_glow = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_TARGET, PLAT_W / 4, PLAT_H / 4);
            SDL_SetTextureScaleMode(g_glow, SDL_SCALEMODE_LINEAR);
            SDL_SetTextureBlendMode(g_glow, SDL_BLENDMODE_ADD);
        }
        SDL_SetRenderTarget(g_ren, g_glow);
        SDL_SetTextureScaleMode(g_tex, SDL_SCALEMODE_LINEAR);
        SDL_RenderTexture(g_ren, g_tex, NULL, NULL);
        SDL_SetTextureScaleMode(g_tex, SDL_SCALEMODE_NEAREST);
        if (!g_vin) {
            /* kenar kararması: ortası saydam, köşelere doğru siyahlaşan doku */
            g_vin = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, 64, 48);
            static uint32_t v[64 * 48];
            for (int y = 0; y < 48; y++)
                for (int x = 0; x < 64; x++) {
                    float dx = (x + 0.5f) / 32.f - 1, dy = (y + 0.5f) / 24.f - 1;
                    float d = SDL_sqrtf(dx * dx * 0.85f + dy * dy), a = (d - 0.80f) / 0.60f;   /* köşedeki skor ve canlar okunabilsin */
                    a = a < 0 ? 0 : a > 1 ? 1 : a;
                    v[y * 64 + x] = (uint32_t)(a * a * 150) << 24;
                }
            SDL_UpdateTexture(g_vin, NULL, v, 64 * 4);
            SDL_SetTextureScaleMode(g_vin, SDL_SCALEMODE_LINEAR);
            SDL_SetTextureBlendMode(g_vin, SDL_BLENDMODE_BLEND);
        }
    }
    SDL_SetRenderTarget(g_ren, NULL);
    SDL_SetRenderDrawColor(g_ren, 0, 0, 0, 255);
    SDL_RenderClear(g_ren);
    if (dst.x >= 2) {                      /* yanlarda boşluk var (geniş pencere) */
        if (g_yan == YAN_BANTLAR) yan_bantlar(ow, oh, &dst);
        else if (g_yan == YAN_YANSIMA) yan_yansima(ow, oh);
    }
    if (g_crt) crt_ciz(&dst);
    else SDL_RenderTexture(g_ren, g_up, NULL, &dst);
    if (g_shot[0]) {
        SDL_Surface *sh = SDL_RenderReadPixels(g_ren, NULL);
        if (sh) { SDL_SaveBMP(sh, g_shot); SDL_DestroySurface(sh); }
        g_shot[0] = 0;
    }
    SDL_RenderPresent(g_ren);
    if (g_pace60) {
        const uint64_t per = 1000000000ull / 60;
        uint64_t now = SDL_GetTicksNS();
        if (g_next_ns == 0 || now > g_next_ns + 4 * per) g_next_ns = now;   /* geride kaldıysak yakalamaya çalışma */
        g_next_ns += per;
        if (g_next_ns > now) SDL_DelayPrecise(g_next_ns - now);
    }
}

void plat_set_overlay32(const uint32_t *argb) { g_ov32 = argb; }

void plat_present_rgb(const uint32_t *px) { g_rgb = px; plat_present(); g_rgb = NULL; }
void plat_set_fullscreen(int tam) { SDL_SetWindowFullscreen(g_win, tam != 0); }
int  plat_is_fullscreen(void) { return (SDL_GetWindowFlags(g_win) & SDL_WINDOW_FULLSCREEN) != 0; }

/* CRT: görüntüyü hafif kavisli bir cam gibi çizer (köşeler içe çekilir), üstüne parlama
 * (bulanık kopya, toplamalı) ve kenar kararması bindirir. */
static void crt_ciz(const SDL_FRect *dst)
{
    enum { NX = 32, NY = 24 };
    static SDL_Vertex v[(NX + 1) * (NY + 1)];
    static int ind[NX * NY * 6];
    static int hazir;
    const float kavis = 0.045f;
    for (int j = 0; j <= NY; j++)
        for (int i = 0; i <= NX; i++) {
            float u = (float)i / NX, w = (float)j / NY;
            float cx = u * 2 - 1, cy = w * 2 - 1;
            float px = cx * (1 - kavis * cy * cy), py = cy * (1 - kavis * cx * cx);
            SDL_Vertex *q = &v[j * (NX + 1) + i];
            q->position.x = dst->x + (px + 1) * 0.5f * dst->w;
            q->position.y = dst->y + (py + 1) * 0.5f * dst->h;
            q->tex_coord.x = u; q->tex_coord.y = w;
            q->color.r = q->color.g = q->color.b = 1.f; q->color.a = 1.f;
        }
    if (!hazir) {
        int n = 0;
        for (int j = 0; j < NY; j++)
            for (int i = 0; i < NX; i++) {
                int a = j * (NX + 1) + i, b = a + 1, c = a + NX + 1, d = c + 1;
                ind[n++] = a; ind[n++] = b; ind[n++] = c; ind[n++] = b; ind[n++] = d; ind[n++] = c;
            }
        hazir = 1;
    }
    SDL_RenderGeometry(g_ren, g_up, v, (NX + 1) * (NY + 1), ind, NX * NY * 6);
    /* parlama: aynı ağ, toplamalı, düşük yoğunluk */
    for (int k = 0; k < (NX + 1) * (NY + 1); k++) v[k].color.a = 0.32f;
    SDL_RenderGeometry(g_ren, g_glow, v, (NX + 1) * (NY + 1), ind, NX * NY * 6);
    SDL_RenderTexture(g_ren, g_vin, NULL, dst);
}

void plat_set_yan_sus(int kip) { g_yan = kip; }
void plat_set_crt(int acik) { g_crt = acik; }
int  plat_yan_sus(void) { return g_yan; }

/* Amiga "copper bar"ları: koyu lacivert zemin üstünde sinüsle gezinen yumuşak renk bantları */
static void yan_bantlar(int ow, int oh, const SDL_FRect *oyun)
{
    if (!g_bant || g_bant_h != oh) {
        if (g_bant) SDL_DestroyTexture(g_bant);
        g_bant = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, 1, oh);
        g_bant_yeni = 1;
        SDL_SetTextureScaleMode(g_bant, SDL_SCALEMODE_NEAREST);
        g_bant_h = oh;
    }
    static const float renk[6][3] = { {1.0f, .25f, .15f}, {1.0f, .75f, .1f}, {.2f, .9f, .3f},
                                      {.15f, .6f, 1.0f}, {.7f, .25f, 1.0f}, {1.0f, .3f, .7f} };
    /* Bantlar sabit: oyun sırasında hareket dikkat dağıtıyordu (kullanıcı geri bildirimi).
     * Doku yalnız yükseklik değişince yeniden üretilir. */
    static int uretilen_h = -1;
    float t = 2.0f;
    void *p; int pitch;
    if (uretilen_h == oh && !g_bant_yeni) goto ciz;
    uretilen_h = oh; g_bant_yeni = 0;
    if (!SDL_LockTexture(g_bant, NULL, &p, &pitch)) return;
    float bw = oh / 16.f;
    for (int y = 0; y < oh; y++) {
        float v = (float)y / oh;
        float r = 6 + 10 * v, g = 4 + 6 * v, b = 18 + 20 * v;            /* zemin */
        for (int i = 0; i < 6; i++) {
            float c = oh * (0.5f + 0.42f * SDL_sinf(t * (0.55f + 0.13f * i) + i * 1.7f));
            float d = (y - c) / bw;
            if (d > -1 && d < 1) {
                float k = 1 - d * d;                                    /* bant içi parlaklık */
                float parlak = 0.55f * k + 0.45f * k * k * k * k;       /* ortada beyaza yakın şerit */
                r += 200 * renk[i][0] * parlak; g += 200 * renk[i][1] * parlak; b += 200 * renk[i][2] * parlak;
            }
        }
        uint32_t R = r > 255 ? 255 : (uint32_t)r, G = g > 255 ? 255 : (uint32_t)g, B = b > 255 ? 255 : (uint32_t)b;
        *(uint32_t *)((uint8_t *)p + (size_t)y * pitch) = 0xff000000u | R << 16 | G << 8 | B;
    }
    SDL_UnlockTexture(g_bant);
ciz:;
    SDL_FRect sol = { 0, 0, oyun->x, (float)oh }, sag = { oyun->x + oyun->w, 0, ow - oyun->x - oyun->w, (float)oh };
    SDL_SetTextureColorMod(g_bant, 255, 255, 255);
    if (sol.w > 0) SDL_RenderTexture(g_ren, g_bant, NULL, &sol);
    if (sag.w > 0) SDL_RenderTexture(g_ren, g_bant, NULL, &sag);
    /* oyun alanının kenarında ince koyu çizgi: süs ile oyun karışmasın */
    SDL_SetRenderDrawColor(g_ren, 0, 0, 0, 255);
    SDL_FRect k1 = { oyun->x - 3, 0, 3, (float)oh }, k2 = { oyun->x + oyun->w, 0, 3, (float)oh };
    SDL_RenderFillRect(g_ren, &k1); SDL_RenderFillRect(g_ren, &k2);
}

/* Yansıma: oyunun çok küçültülmüş kopyası tüm pencereye yumuşakça yayılır ve karartılır */
static void yan_yansima(int ow, int oh)
{
    if (!g_mini) {
        g_mini = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_TARGET, 16, 12);
        SDL_SetTextureScaleMode(g_mini, SDL_SCALEMODE_LINEAR);
    }
    SDL_SetRenderTarget(g_ren, g_mini);
    SDL_SetTextureScaleMode(g_tex, SDL_SCALEMODE_LINEAR);
    SDL_RenderTexture(g_ren, g_tex, NULL, NULL);
    SDL_SetTextureScaleMode(g_tex, SDL_SCALEMODE_NEAREST);
    SDL_SetRenderTarget(g_ren, NULL);
    SDL_SetTextureColorMod(g_mini, 110, 110, 110);
    SDL_FRect tam = { 0, 0, (float)ow, (float)oh };
    SDL_RenderTexture(g_ren, g_mini, NULL, &tam);
}

void plat_toggle_fullscreen(void)
{
    bool fs = (SDL_GetWindowFlags(g_win) & SDL_WINDOW_FULLSCREEN) != 0;
    SDL_SetWindowFullscreen(g_win, !fs);
}

/* -------------------------------------------------------------- giriş */

static int sdl_to_vk(SDL_Keycode k)
{
    if (k >= SDLK_A && k <= SDLK_Z) return 'A' + (int)(k - SDLK_A);
    if (k >= SDLK_0 && k <= SDLK_9) return '0' + (int)(k - SDLK_0);
    if (k >= SDLK_F1 && k <= SDLK_F12) return VK_F1 + (int)(k - SDLK_F1);
    if (k >= SDLK_KP_1 && k <= SDLK_KP_9) return 0x61 + (int)(k - SDLK_KP_1);
    switch (k) {
    case SDLK_KP_0: return 0x60;
    case SDLK_BACKSPACE: return VK_BACK;
    case SDLK_TAB: return VK_TAB;
    case SDLK_RETURN: case SDLK_KP_ENTER: return VK_RETURN;
    case SDLK_LSHIFT: case SDLK_RSHIFT: return VK_SHIFT;
    case SDLK_LCTRL: case SDLK_RCTRL: return VK_CONTROL;
    case SDLK_LALT: case SDLK_RALT: return VK_MENU;
    case SDLK_PAUSE: return VK_PAUSE;
    case SDLK_ESCAPE: return VK_ESCAPE;
    case SDLK_SPACE: return VK_SPACE;
    case SDLK_PAGEUP: return VK_PRIOR;
    case SDLK_PAGEDOWN: return VK_NEXT;
    case SDLK_END: return VK_END;
    case SDLK_HOME: return VK_HOME;
    case SDLK_LEFT: return VK_LEFT;
    case SDLK_UP: return VK_UP;
    case SDLK_RIGHT: return VK_RIGHT;
    case SDLK_DOWN: return VK_DOWN;
    case SDLK_INSERT: return VK_INSERT;
    case SDLK_DELETE: return VK_DELETE;
    case SDLK_MINUS: return 0xBD;
    case SDLK_EQUALS: return 0xBB;
    case SDLK_PERIOD: return 0xBE;
    case SDLK_COMMA: return 0xBC;
    case SDLK_SLASH: return 0xBF;
    case SDLK_SEMICOLON: return 0xBA;
    case 0xE7:  return VK_TR_C;   /* ç */
    case 0x11F: return VK_TR_G;   /* ğ */
    case 0x131: return VK_TR_I;   /* ı */
    case 0xF6:  return VK_TR_O;   /* ö */
    case 0x15F: return VK_TR_S;   /* ş */
    case 0xFC:  return VK_TR_U;   /* ü */
    default: return 0;
    }
}

static float mouse_scale(void)
{
    int ww, wh;
    SDL_GetWindowSize(g_win, &ww, &wh);
    float s = SDL_min((float)ww / PLAT_W, (float)wh / PLAT_H);
    return s > 0 ? s : 1;
}

int plat_poll_event(PlatEvent *ev)
{
    SDL_Event e;
    memset(ev, 0, sizeof *ev);
    if (sahte_girdi(ev)) return 1;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_EVENT_QUIT:
            ev->type = PEV_QUIT; return 1;
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP: {
            int down = e.type == SDL_EVENT_KEY_DOWN;
            /* Alt+Enter ve F11: tam ekran aç/kapa (oyuna iletilmez) */
            if (down && ((e.key.key == SDLK_RETURN && (e.key.mod & SDL_KMOD_ALT)) || e.key.key == SDLK_F11)) {
                if (!e.key.repeat) plat_toggle_fullscreen();
                continue;
            }
            if (e.key.key == SDLK_F9) { if (down && !e.key.repeat) g_shot_wanted = 1; continue; }   /* screenshot */
            int vk = sdl_to_vk(e.key.key);
            if (!vk) continue;
            g_keys[vk] = (uint8_t)down;
            ev->type = down ? PEV_KEYDOWN : PEV_KEYUP;
            ev->key = vk; ev->repeat = e.key.repeat;
            return 1;
        }
        case SDL_EVENT_MOUSE_MOTION: {
            float s = mouse_scale();
            g_cx += e.motion.xrel / s; g_cy += e.motion.yrel / s;
            g_cx = SDL_clamp(g_cx, 0, PLAT_W - 1); g_cy = SDL_clamp(g_cy, 0, PLAT_H - 1);
            continue;
        }
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            ev->type = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN ? PEV_MOUSEDOWN : PEV_MOUSEUP;
            ev->button = e.button.button == SDL_BUTTON_LEFT ? 1 : e.button.button == SDL_BUTTON_RIGHT ? 2 : 3;
            return 1;
        case SDL_EVENT_WINDOW_FOCUS_GAINED:
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            g_focus = e.type == SDL_EVENT_WINDOW_FOCUS_GAINED;
            if (!g_oto) SDL_SetWindowRelativeMouseMode(g_win, g_focus);
            if (!g_focus) memset(g_keys, 0, sizeof g_keys);
            ev->type = PEV_ACTIVATE; ev->active = g_focus;
            return 1;
        default:
            continue;
        }
    }
    return 0;
}

int plat_klavye_turkce_q(void)
{
    return SDL_GetKeyFromScancode(SDL_SCANCODE_I, SDL_KMOD_NONE, false) == 0x131;
}

void plat_get_cursor(int *x, int *y) { *x = (int)g_cx; *y = (int)g_cy; }
void plat_set_cursor(int x, int y) { g_cx = (float)x; g_cy = (float)y; }
int  plat_key_down(int vk) { return vk >= 0 && vk < 256 && g_keys[vk]; }

/* -------------------------------------------------------------- zaman */

uint32_t plat_ticks_ms(void) { return (uint32_t)SDL_GetTicks(); }
uint64_t plat_perf_counter(void) { return SDL_GetPerformanceCounter(); }
uint64_t plat_perf_freq(void) { return SDL_GetPerformanceFrequency(); }
void     plat_sleep_ms(uint32_t ms) { SDL_Delay(ms); }

/* ------------------------------------------------------------ dosyalar */

const char *plat_base_path(void) { return SDL_GetBasePath(); }

/* ------------------------------------------------------------ oyun klasörü seçimi
 * .app paketinde (ya da exe oyun klasörünün dışındayken) ilk açılışta oyuncuya
 * DX-Ball 1.09 klasörünü seçtirir. plat_init'ten önce çağrılır; kendi SDL_Init'ini yapar. */
typedef struct { int bitti; char *yol; size_t n; } KlasorSecim;

static void SDLCALL klasor_cb(void *ud, const char *const *liste, int filtre)
{
    (void)filtre;
    KlasorSecim *k = (KlasorSecim *)ud;
    if (liste && liste[0]) SDL_strlcpy(k->yol, liste[0], k->n);
    else k->yol[0] = 0;
    k->bitti = 1;
}

int plat_mesaj(const char *baslik, const char *metin, int hata)
{
    SDL_InitSubSystem(SDL_INIT_VIDEO);
    const SDL_MessageBoxButtonData d[2] = {
        { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Tamam / OK" },
        { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Vazgeç / Cancel" },
    };
    SDL_MessageBoxData m = { hata ? SDL_MESSAGEBOX_ERROR : SDL_MESSAGEBOX_INFORMATION, NULL, baslik, metin, 2, d, NULL };
    int sec = 0;
    if (!SDL_ShowMessageBox(&m, &sec)) sec = 0;
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    return sec;
}

int plat_klasor_sec(char *yol, size_t n)
{
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) return 0;
    KlasorSecim k = { 0, yol, n };
    yol[0] = 0;
    SDL_ShowOpenFolderDialog(klasor_cb, &k, NULL, NULL, false);
    while (!k.bitti) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) { if (e.type == SDL_EVENT_QUIT) { /* pencere yok: yok say */ } }
        SDL_Delay(15);
    }
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    return yol[0] != 0;
}
void plat_set_data_dir(const char *dir) { SDL_strlcpy(g_data, dir, sizeof g_data); }
const char *plat_data_dir(void) { return g_data; }

typedef struct { const char *want; char found[512]; } FindCtx;

static SDL_EnumerationResult SDLCALL find_cb(void *ud, const char *dir, const char *name)
{
    FindCtx *c = (FindCtx *)ud; (void)dir;
    if (SDL_strcasecmp(name, c->want) == 0) { SDL_strlcpy(c->found, name, sizeof c->found); return SDL_ENUM_SUCCESS; }
    return SDL_ENUM_CONTINUE;
}

/* dir içinde adı harf duyarsız bul; tam yolu out'a yaz */
static int resolve(const char *dir, const char *name, char *out, size_t n)
{
    SDL_snprintf(out, n, "%s/%s", dir, name);
    if (SDL_GetPathInfo(out, NULL)) return 1;
    FindCtx c = { name, "" };
    SDL_EnumerateDirectory(dir, find_cb, &c);
    if (!c.found[0]) return 0;
    SDL_snprintf(out, n, "%s/%s", dir, c.found);
    return 1;
}

void plat_set_overlay_dir(const char *dir) { SDL_strlcpy(g_katman, dir ? dir : "", sizeof g_katman); }
const char *plat_overlay_dir(void) { return g_katman; }

FILE *plat_fopen_katman(const char *name, const char *mode)
{
    char p[1024];
    if (!g_katman[0] || !resolve(g_katman, name, p, sizeof p)) return NULL;
    return fopen(p, mode);
}

FILE *plat_fopen_dizin(const char *dir, const char *name, const char *mode)
{
    char p[1024];
    if (!dir || !dir[0] || !resolve(dir, name, p, sizeof p)) return NULL;
    return fopen(p, mode);
}

FILE *plat_fopen(const char *name, const char *mode)
{
    char p[1024];
    if (mode[0] == 'r') { FILE *k = plat_fopen_katman(name, mode); if (k) return k; }
    if (!resolve(g_data, name, p, sizeof p) && mode[0] == 'r') return NULL;
    return fopen(p, mode);
}

void *plat_load_file(const char *name, size_t *size)
{
    FILE *f = plat_fopen(name, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    void *b = malloc(n > 0 ? (size_t)n : 1);
    if (b && fread(b, 1, (size_t)n, f) != (size_t)n) { free(b); b = NULL; }
    fclose(f);
    if (b && size) *size = (size_t)n;
    return b;
}

/* Kayıt klasörü ilk ihtiyaçta belirlenir: ayarlar.ini plat_init'ten ÖNCE okunuyor
 * (tam ekran ayarı pencere açılmadan bilinmeli). SDL_GetPrefPath SDL_Init gerektirmez. */
static void kayit_dizini_hazirla(void)
{
    if (g_save) return;
    const char *kd = SDL_getenv("DXB_KAYIT_DIZIN");   /* sınama: gerçek kayıtlara dokunma */
    if (kd) { size_t n = SDL_strlen(kd); g_save = (char *)SDL_malloc(n + 2); SDL_snprintf(g_save, n + 2, "%s/", kd); }
    else {
        char *pref = SDL_GetPrefPath("DXBall-Recomp", "DX-Ball");
        if (pref) { g_save = SDL_strdup(pref); SDL_free(pref); }
    }
}

/* RecompLauncher / taşınabilir kip: kayıtlar {data}/saves altında (plat_init'ten önce çağrılmalı) */
void plat_set_kayit_dizini(const char *dizin)
{
    if (!dizin || !*dizin) return;
    SDL_CreateDirectory(dizin);
    size_t n = SDL_strlen(dizin);
    SDL_free(g_save);
    g_save = (char *)SDL_malloc(n + 2);
    SDL_snprintf(g_save, n + 2, "%s/", dizin);
}

/* kayıt klasöründe eski adlı dosyayı yeni ada taşır (yeni yoksa) */
void plat_save_tasi(const char *eski, const char *yeni)
{
    char e[1024], y[1024];
    kayit_dizini_hazirla();
    if (!g_save || !resolve(g_save, eski, e, sizeof e)) return;
    if (resolve(g_save, yeni, y, sizeof y)) return;
    SDL_snprintf(y, sizeof y, "%s%s", g_save, yeni);
    SDL_RenamePath(e, y);
}

const char *plat_kayit_dizini(void) { kayit_dizini_hazirla(); return g_save; }

void plat_save_sil(const char *name)
{
    kayit_dizini_hazirla();
    char p[1024];
    if (g_save && resolve(g_save, name, p, sizeof p)) SDL_RemovePath(p);
}

FILE *plat_fopen_save(const char *name, const char *mode)
{
    char p[1024];
    kayit_dizini_hazirla();
    if (!g_save) return plat_fopen(name, mode);
    if (resolve(g_save, name, p, sizeof p)) return fopen(p, mode);
    /* Henüz kayıt yoksa okumada oyun klasöründeki özgün dosya kullanılır. */
    if (mode[0] == 'r') return plat_fopen(name, mode);
    SDL_snprintf(p, sizeof p, "%s%s", g_save, name);
    return fopen(p, mode);
}
