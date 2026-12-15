/*
 * Platform katmanı deneme programı.
 *   1-5        : PCX resimleri (intro, mainmenu, highscor, mbbkgrnd, bigbolt)
 *   sol tık    : ses efekti (imlecin yatay konumuna göre sağ/sol, dikey konuma göre hız)
 *   sağ tık    : paleti karartıp geri aç (SetEntries ile renk geçişi)
 *   M          : sıradaki .MDS müziği, N: müziği durdur, P: duraklat
 *   Alt+Enter  : tam ekran, Esc: çıkış
 * Kullanım: gosterici [oyun klasörü]
 */
#include "../../src/plat/plat.h"
#include <stdlib.h>
#include <string.h>

static uint8_t pal[256 * 4];

static int load_pcx(const char *name, DDSurf *dst)
{
    size_t n; uint8_t *d = (uint8_t *)plat_load_file(name, &n);
    if (!d || n < 128 + 769) { free(d); return -1; }
    int w = (d[8] | d[9] << 8) - (d[4] | d[5] << 8) + 1;
    int h = (d[10] | d[11] << 8) - (d[6] | d[7] << 8) + 1;
    int bpl = d[66] | d[67] << 8;
    memset(dst->px, 0, (size_t)dst->pitch * dst->h);
    size_t p = 128;
    for (int y = 0; y < h; y++) {
        int x = 0;
        while (x < bpl && p < n - 769) {
            uint8_t c = d[p++]; int run = 1;
            if ((c & 0xC0) == 0xC0) { run = c & 0x3F; c = d[p++]; }
            while (run--) { if (x < w && x < dst->w && y < dst->h) dst->px[y * dst->pitch + x] = c; x++; }
        }
    }
    if (d[n - 769] == 0x0C)
        for (int i = 0; i < 256; i++) { pal[4*i] = d[n-768+3*i]; pal[4*i+1] = d[n-767+3*i]; pal[4*i+2] = d[n-766+3*i]; pal[4*i+3] = 0; }
    free(d);
    return 0;
}

static int brightest(void)
{
    int best = 0, bv = -1;
    for (int i = 0; i < 256; i++) { int v = pal[4*i] + pal[4*i+1] + pal[4*i+2]; if (v > bv) { bv = v; best = i; } }
    return best;
}

int main(int argc, char **argv)
{
    plat_set_data_dir(argc > 1 ? argv[1] : "indirilen/dxball-1.09");
    if (plat_init("DX-Ball recomp - platform denemesi", 0)) return 1;

    static const char *pcx[] = { "intro.pcx", "mainmenu.pcx", "highscor.pcx", "mbbkgrnd.pcx", "bigbolt.pcx" };
    static const char *wav[] = { "bang.wav", "boing.wav", "glass.wav", "peow!.wav", "fanfare.wav", "thudclap.wav" };
    static const char *mds[] = { "ethno_pa.mds", "acker-gs.mds", "freebee.mds", "gmfigaro.mds", "brain.mds", "12flight.mds" };

    DDSurf *bg = dds_create(PLAT_W, PLAT_H);
    if (load_pcx(pcx[0], bg)) { fprintf(stderr, "PCX okunamadi: %s/%s\n", plat_data_dir(), pcx[0]); }
    plat_set_palette(0, 256, pal);
    int cursor_col = brightest();

    int snd[6];
    for (int i = 0; i < 6; i++) {
        size_t n; void *d = plat_load_file(wav[i], &n);
        snd[i] = d ? snd_create_wav(d, n) : -1;
        free(d);
    }
    if (getenv("DXB_OTO")) {   /* otomatik sınama: her resmi çiz ve kaydet, müzikleri ayrıştır, sessiz */
        for (int i = 0; i < 5; i++) {
            char out[64]; int ok = load_pcx(pcx[i], bg) == 0;
            plat_set_palette(0, 256, pal);
            dds_bltfast(plat_screen(), 0, 0, bg, NULL, DDBLTFAST_NOCOLORKEY);
            DDRect r = { 100, 100, 140, 140 };
            dds_blt(plat_screen(), &r, NULL, NULL, DDBLT_COLORFILL, (uint8_t)brightest());
            snprintf(out, sizeof out, "build/oto_%d.bmp", i);
            plat_debug_screenshot(out); plat_present();
            printf("%s: %s\n", pcx[i], ok ? "tamam" : "HATA");
        }
        for (int i = 0; i < 6; i++) printf("%s: kanal %d\n", wav[i], snd[i]);
        for (int i = 0; i < 6; i++) {
            size_t n; void *d = plat_load_file(mds[i], &n); uint32_t tk = 0, tp = 0;
            int ne = d ? mus_debug_parse(d, n, &tk, &tp) : -1;
            printf("%s: %d olay, %u tik, %u tempo\n", mds[i], ne, tk, tp);
            free(d);
        }
        /* ses: bang sağa, 0,3 sn sonra boing sola ve iki kat hızla */
        snd_set_pan(snd[0], 10000); snd_play(snd[0], 0);
        plat_sleep_ms(300);
        snd_set_pan(snd[1], -10000); snd_set_frequency(snd[1], 88200); snd_play(snd[1], 0);
        plat_sleep_ms(900);
        if (getenv("DXB_MIDI_LOG")) {   /* müzik zamanlaması: 3 sn çal (günlüğe) */
            size_t n; void *d = plat_load_file(mds[0], &n);
            mus_play(d, n, 0); plat_sleep_ms(3000); mus_stop(); free(d);
        }
        printf("bang durum %u, boing durum %u\n", snd_status(snd[0]), snd_status(snd[1]));
        plat_shutdown();
        return 0;
    }
    int ws = 0, ms = -1, paused = 0;
    void *mdata = NULL;
    uint32_t fade_t = 0;

    for (int run = 1; run;) {
        PlatEvent e;
        while (plat_poll_event(&e)) {
            if (e.type == PEV_QUIT) run = 0;
            else if (e.type == PEV_KEYDOWN && !e.repeat) {
                if (e.key == VK_ESCAPE) run = 0;
                else if (e.key >= '1' && e.key <= '5') {
                    load_pcx(pcx[e.key - '1'], bg); plat_set_palette(0, 256, pal); cursor_col = brightest();
                } else if (e.key == 'M') {
                    ms = (ms + 1) % 6;
                    size_t n; free(mdata); mdata = plat_load_file(mds[ms], &n);
                    if (mdata && mus_play(mdata, n, 1) == 0) printf("muzik: %s\n", mds[ms]);
                    paused = 0;
                } else if (e.key == 'N') mus_stop();
                else if (e.key == 'P') mus_pause(paused = !paused);
            } else if (e.type == PEV_MOUSEDOWN && e.button == 1) {
                int x, y; plat_get_cursor(&x, &y);
                int id = snd[ws]; ws = (ws + 1) % 6;
                snd_set_pan(id, (x - PLAT_W / 2) * 20);
                snd_set_frequency(id, 0);
                snd_set_volume(id, 0);
                snd_set_position(id, 0);
                snd_play(id, 0);
            } else if (e.type == PEV_MOUSEDOWN && e.button == 2) fade_t = plat_ticks_ms();
        }
        /* Palet geçişi: 1 sn karar, 1 sn açıl */
        if (fade_t) {
            uint32_t t = plat_ticks_ms() - fade_t;
            int k = t < 1000 ? 256 - (int)(t * 256 / 1000) : t < 2000 ? (int)((t - 1000) * 256 / 1000) : 256;
            uint8_t tmp[256 * 4];
            for (int i = 0; i < 256 * 4; i++) tmp[i] = (i & 3) == 3 ? 0 : (uint8_t)(pal[i] * k / 256);
            plat_set_palette(0, 256, tmp);
            if (t >= 2000) fade_t = 0;
        }
        DDSurf *scr = plat_screen();
        dds_bltfast(scr, 0, 0, bg, NULL, DDBLTFAST_NOCOLORKEY);
        int x, y; plat_get_cursor(&x, &y);
        DDRect r = { x - 3, y - 3, x + 4, y + 4 };
        if (r.left < 0) r.left = 0; if (r.top < 0) r.top = 0;
        if (r.right > PLAT_W) r.right = PLAT_W; if (r.bottom > PLAT_H) r.bottom = PLAT_H;
        dds_blt(scr, &r, NULL, NULL, DDBLT_COLORFILL, (uint8_t)cursor_col);
        plat_present();
    }
    free(mdata);
    dds_free(bg);
    plat_shutdown();
    return 0;
}
