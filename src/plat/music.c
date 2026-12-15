/*
 * .MDS müzik çalar.
 *
 * MDS = Microsoft'un MIDI akış dosyası: RIFF 'MIDS', 'fmt ' (zaman bölümü,
 * en büyük tampon, bayraklar) ve 'data' (bloklar: başlangıç tıkı + bayt sayısı +
 * MIDIEVENT dizisi). Bayrak 1 (MDS_F_NOSTREAMID) ise olaylar 8 bayt:
 * (delta, olay); değilse 12 bayt: (delta, akış kimliği, olay).
 * Olayın üst baytı tür: 0 kısa MIDI mesajı, 1 tempo (µs/çeyrek nota), 2 NOP;
 * 0x80 bitli olaylar uzun olaydır, ardından dörde yuvarlanmış veri gelir.
 *
 * Çıkış: Windows'ta midiOut (oyunun kullandığı aynı GM sentezleyici).
 * Diğer sistemlerde şimdilik sessiz; yazılım sentezleyici sonra eklenecek.
 */
#include "plat.h"
#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>

/* DXB_MIDI_LOG=dosya: mesajları sentezleyici yerine zamanlarıyla dosyaya yazar (sessiz sınama) */
/* DXB_MUS_IZ: çağrıları stderr'e yazar */
#define IZ(...) do { if (SDL_getenv("DXB_MUS_IZ")) { fprintf(stderr, "[muzik %llu ms] ", (unsigned long long)SDL_GetTicks()); fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } } while (0)

static FILE *g_log;
static uint64_t g_log_t0;

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
static HMIDIOUT g_out;
static void dev_open(void)  { if (!g_out) midiOutOpen(&g_out, MIDI_MAPPER, 0, 0, CALLBACK_NULL); }
static void dev_msg(uint32_t m) { if (g_out) midiOutShortMsg(g_out, m); }
static void dev_close(void) { if (g_out) { midiOutReset(g_out); midiOutClose(g_out); g_out = NULL; } }
#elif defined(__APPLE__)
/* macOS: sistemin yerleşik General MIDI sentezleyicisi (Apple DLS Synth) -> varsayılan ses çıkışı.
 * Windows'taki MIDI_MAPPER'ın karşılığı; ses bankası ya da indirme gerekmez. */
#include <AudioToolbox/AudioToolbox.h>
static AudioUnit g_synth, g_cikis;
static void dev_close(void)
{
    if (g_cikis) { AudioOutputUnitStop(g_cikis); AudioUnitUninitialize(g_cikis); AudioComponentInstanceDispose(g_cikis); g_cikis = NULL; }
    if (g_synth) { AudioUnitUninitialize(g_synth); AudioComponentInstanceDispose(g_synth); g_synth = NULL; }
}
static void dev_open(void)
{
    if (g_synth) return;
    AudioComponentDescription d;
    memset(&d, 0, sizeof d);
    d.componentType = kAudioUnitType_MusicDevice;
    d.componentSubType = kAudioUnitSubType_DLSSynth;
    d.componentManufacturer = kAudioUnitManufacturer_Apple;
    AudioComponent c = AudioComponentFindNext(NULL, &d);
    if (!c || AudioComponentInstanceNew(c, &g_synth) != noErr) { g_synth = NULL; return; }
    d.componentType = kAudioUnitType_Output;
    d.componentSubType = kAudioUnitSubType_DefaultOutput;
    c = AudioComponentFindNext(NULL, &d);
    if (!c || AudioComponentInstanceNew(c, &g_cikis) != noErr) { g_cikis = NULL; dev_close(); return; }
    AudioUnitConnection baglanti = { g_synth, 0, 0 };
    if (AudioUnitSetProperty(g_cikis, kAudioUnitProperty_MakeConnection, kAudioUnitScope_Input, 0, &baglanti, sizeof baglanti) != noErr ||
        AudioUnitInitialize(g_synth) != noErr || AudioUnitInitialize(g_cikis) != noErr || AudioOutputUnitStart(g_cikis) != noErr) {
        dev_close();
    }
}
static void dev_msg(uint32_t m)
{
    if (g_synth) MusicDeviceMIDIEvent(g_synth, m & 0xff, (m >> 8) & 0xff, (m >> 16) & 0xff, 0);
}
#else
/* Diğer sistemler (Linux): şimdilik sessiz; yazılım sentezleyici sonra eklenebilir. */
static void dev_open(void) {}
static void dev_msg(uint32_t m) { (void)m; }
static void dev_close(void) {}
#endif

/* ------------------------------------------------------------ yazılım sentezleyici
 * İsteğe bağlı: TinySoundFont + GM ses bankası (GeneralUser GS). Sistemin sentezleyicisi
 * yerine müziği kendimiz üretiriz; çıkış efektlerle aynı karıştırıcıdan geçer
 * (Windows/Mac/Linux aynı tınlar, ileride ses filtresi müziğe de uygulanabilir). */
#include "tsf.h"
static tsf       *g_tsf;
static SDL_Mutex *g_tsf_kilit;
static int        g_yazilim;

int mus_sentezleyici(int yazilim, const char *sf2)
{
    if (!yazilim) { g_yazilim = 0; return 0; }
    if (!g_tsf) {
        if (!sf2) return -1;
        g_tsf = tsf_load_filename(sf2);
        if (!g_tsf) return -1;
        tsf_set_output(g_tsf, TSF_STEREO_INTERLEAVED, 44100, -4.0f);
        tsf_set_max_voices(g_tsf, 96);
        tsf_channel_set_bank_preset(g_tsf, 9, 128, 0);       /* 10. kanal: davul */
        g_tsf_kilit = SDL_CreateMutex();
    }
    g_yazilim = 1;
    return 0;
}

int mus_yazilim_acik(void) { return g_yazilim && g_tsf; }

static void tsf_mesaj(uint32_t m)
{
    int st = m & 0xf0, ch = m & 0x0f, d1 = (m >> 8) & 0x7f, d2 = (m >> 16) & 0x7f;
    SDL_LockMutex(g_tsf_kilit);
    switch (st) {
    case 0x90: if (d2) tsf_channel_note_on(g_tsf, ch, d1, d2 / 127.f); else tsf_channel_note_off(g_tsf, ch, d1); break;
    case 0x80: tsf_channel_note_off(g_tsf, ch, d1); break;
    case 0xB0: tsf_channel_midi_control(g_tsf, ch, d1, d2); break;
    case 0xC0: tsf_channel_set_presetnumber(g_tsf, ch, d1, ch == 9); break;
    case 0xE0: tsf_channel_set_pitchwheel(g_tsf, ch, d1 | (d2 << 7)); break;
    default: break;
    }
    SDL_UnlockMutex(g_tsf_kilit);
}

/* Ses karıştırıcısı her tamponda çağırır: müziği tampona ekler (stereo float) */
void mus_render_ekle(float *buf, int kare)
{
    if (!g_yazilim || !g_tsf) return;
    SDL_LockMutex(g_tsf_kilit);
    tsf_render_float(g_tsf, buf, kare, 1);
    SDL_UnlockMutex(g_tsf_kilit);
}

static void out_open(void)
{
    const char *lp = SDL_getenv("DXB_MIDI_LOG");
    if (lp) { g_log = fopen(lp, "w"); g_log_t0 = SDL_GetTicksNS(); }
    if (!g_log && !mus_yazilim_acik()) dev_open();
}
static SDL_AtomicInt g_duzey_yuzde;   /* 0..100; 0 başlangıçta "özgün" anlamına gelmesin diye -1 ile */
static int duzey_yuzde(void) { int v = SDL_GetAtomicInt(&g_duzey_yuzde); return v == 0 ? 100 : v - 1; }
void mus_duzey(int duzey)
{
    if (duzey < 0) duzey = 0;
    if (duzey > 10) duzey = 10;
    SDL_SetAtomicInt(&g_duzey_yuzde, duzey * duzey + 1);   /* karesel eğri, yüzde (+1 kodlama) */
}

/* Müzik düzeyi: nota-açma şiddeti ve kanal ses düzeyi (CC7) ölçeklenir */
static uint32_t duzeyle(uint32_t m)
{
    int y = duzey_yuzde();
    if (y >= 100) return m;
    uint32_t st = m & 0xf0, d1 = (m >> 8) & 0x7f, d2 = (m >> 16) & 0x7f;
    if ((st == 0x90 && d2 > 0) || (st == 0xB0 && d1 == 7)) {
        d2 = d2 * (uint32_t)y / 100;
        if (st == 0x90 && d2 == 0) d2 = 0;      /* şiddet 0 = nota kapama: sessizde nota hiç duyulmaz */
        m = (m & 0xffffu) | (d2 << 16);
    }
    return m;
}

static void out_msg(uint32_t m)
{
    m = duzeyle(m);
    if (g_log) fprintf(g_log, "%.3f %06x\n", (SDL_GetTicksNS() - g_log_t0) / 1e6, (unsigned)m);
    else if (mus_yazilim_acik()) tsf_mesaj(m);
    else dev_msg(m);
}
static void out_close(void)
{
    if (g_log) { fclose(g_log); g_log = NULL; }
    else if (mus_yazilim_acik()) { SDL_LockMutex(g_tsf_kilit); tsf_reset(g_tsf); tsf_channel_set_bank_preset(g_tsf, 9, 128, 0); SDL_UnlockMutex(g_tsf_kilit); }
    else dev_close();
}

typedef struct { uint32_t tick; uint32_t ev; } MEv;   /* mutlak tık + olay */

static MEv *g_ev; static int g_nev;
static uint32_t g_div = 96;
static SDL_Thread *g_th;
static SDL_AtomicInt g_run, g_pause;
static int g_loop;

static uint32_t rd32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

static int parse(const uint8_t *d, size_t size)
{
    if (size < 12 || memcmp(d, "RIFF", 4) || memcmp(d + 8, "MIDS", 4)) return -1;
    uint32_t flags = 1;
    const uint8_t *data = NULL; uint32_t dlen = 0;
    for (size_t i = 12; i + 8 <= size;) {
        uint32_t n = rd32(d + i + 4);
        if (n > size - i - 8) n = (uint32_t)(size - i - 8);
        if (!memcmp(d + i, "fmt ", 4) && n >= 12) { g_div = rd32(d + i + 8); flags = rd32(d + i + 16); }
        else if (!memcmp(d + i, "data", 4)) { data = d + i + 8; dlen = n; }
        i += 8 + n + (n & 1);
    }
    if (!data || dlen < 4 || !g_div) return -1;
    uint32_t nblk = rd32(data);
    int esz = (flags & 1) ? 8 : 12;
    free(g_ev); g_ev = (MEv *)malloc(sizeof(MEv) * (dlen / 8 + 1)); g_nev = 0;
    uint32_t tick = 0;
    size_t p = 4;
    for (uint32_t b = 0; b < nblk && p + 8 <= dlen; b++) {
        uint32_t len = rd32(data + p + 4);
        size_t q = p + 8, end = p + 8 + len;
        if (end > dlen) end = dlen;
        while (q + esz <= end) {
            uint32_t delta = rd32(data + q);
            uint32_t ev = rd32(data + q + esz - 4);
            q += esz;
            tick += delta;
            if (ev & 0x80000000u) { q += ((ev & 0xFFFFFFu) + 3) & ~3u; continue; }  /* uzun olay: atla */
            g_ev[g_nev].tick = tick; g_ev[g_nev].ev = ev; g_nev++;
        }
        p = end;
    }
    return g_nev ? 0 : -1;
}

static void all_notes_off(void)
{
    for (int c = 0; c < 16; c++) { out_msg(0xB0 | c | (123 << 8)); out_msg(0xB0 | c | (121 << 8)); }
}

static int SDLCALL player(void *ud)
{
    (void)ud;
    out_open();
#if defined(_WIN32)
    IZ("cikis aygiti %s", mus_yazilim_acik() ? "yazilim (TinySoundFont)" : g_out ? "acik" : (g_log ? "gunluk" : "ACILAMADI"));
#elif defined(__APPLE__)
    IZ("cikis aygiti %s", mus_yazilim_acik() ? "yazilim (TinySoundFont)" : g_synth ? "acik (DLS)" : (g_log ? "gunluk" : "ACILAMADI"));
#endif
    do {
        uint32_t tempo = 500000;                       /* µs / çeyrek nota */
        uint64_t t0 = SDL_GetTicksNS(), pause_ns = 0;
        double ns_at_tick = 0; uint32_t last_tick = 0;
        for (int i = 0; i < g_nev && SDL_GetAtomicInt(&g_run); i++) {
            const MEv *e = &g_ev[i];
            ns_at_tick += (double)(e->tick - last_tick) * tempo * 1000.0 / g_div;
            last_tick = e->tick;
            for (;;) {
                if (!SDL_GetAtomicInt(&g_run)) break;
                if (SDL_GetAtomicInt(&g_pause)) {
                    uint64_t ps = SDL_GetTicksNS();
                    all_notes_off();
                    while (SDL_GetAtomicInt(&g_pause) && SDL_GetAtomicInt(&g_run)) SDL_Delay(5);
                    pause_ns += SDL_GetTicksNS() - ps;
                    continue;
                }
                double now = (double)(SDL_GetTicksNS() - t0 - pause_ns);
                if (now >= ns_at_tick) break;
                double wait = ns_at_tick - now;
                SDL_DelayNS(wait > 2e6 ? 1000000 : (Uint64)(wait / 2 + 1));
            }
            if (!SDL_GetAtomicInt(&g_run)) break;
            uint32_t type = (e->ev >> 24) & 0x3F;
            if (type == 0) out_msg(e->ev & 0xFFFFFFu);
            else if (type == 1) tempo = e->ev & 0xFFFFFFu;
        }
        all_notes_off();
    } while (g_loop && SDL_GetAtomicInt(&g_run));
    out_close();
    SDL_SetAtomicInt(&g_run, 0);
    return 0;
}

int mus_play(const void *mds, size_t size, int loop)
{
    IZ("play boy=%zu dongu=%d", size, loop);
    mus_stop();
    if (parse((const uint8_t *)mds, size)) return -1;
    g_loop = loop;
    SDL_SetAtomicInt(&g_pause, 0);
    SDL_SetAtomicInt(&g_run, 1);
    g_th = SDL_CreateThread(player, "muzik", NULL);
    return g_th ? 0 : -1;
}

void mus_stop(void)
{
    IZ("stop");
    SDL_SetAtomicInt(&g_run, 0);
    if (g_th) { SDL_WaitThread(g_th, NULL); g_th = NULL; }
}

void mus_pause(int paused) { IZ("pause %d", paused); SDL_SetAtomicInt(&g_pause, paused != 0); }
int  mus_playing(void) { return SDL_GetAtomicInt(&g_run); }

int mus_debug_parse(const void *mds, size_t size, uint32_t *ticks, uint32_t *tempos)
{
    if (mus_playing()) return -1;
    if (parse((const uint8_t *)mds, size)) return -1;
    uint32_t t = 0;
    for (int i = 0; i < g_nev; i++) if (((g_ev[i].ev >> 24) & 0x3F) == 1) t++;
    if (ticks) *ticks = g_nev ? g_ev[g_nev - 1].tick : 0;
    if (tempos) *tempos = t;
    return g_nev;
}
