#include <stdio.h>
/* DirectSound ikincil tamponlarını taklit eden yazılım karıştırıcı (SDL3 ses akışı). */
#include "plat.h"
#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define MIX_RATE  44100
#define MAX_BUF   256

typedef struct Sample {      /* paylaşılan PCM verisi (DuplicateSoundBuffer aynı veriyi kullanır) */
    int refs;
    float *pcm;              /* kare başına ch kadar örnek, -1..1 */
    uint32_t frames;
    int ch;
    uint32_t rate;
    int bytes_per_frame;     /* SetCurrentPosition bayt cinsinden */
} Sample;

typedef struct Buf {
    Sample *smp;
    double pos;              /* kare cinsinden */
    uint32_t freq;           /* 0: özgün */
    float gain_l, gain_r;
    int32_t vol, pan;
    int playing, looping;
} Buf;

static SDL_AudioStream *g_stream;
static Buf g_buf[MAX_BUF];
static float *g_mix;
static float g_ana = 1.f;            /* ana ses düzeyi (ayar) */
static int g_mix_cap;

/* ------------------------------------------------------------ eski TV hoparlörü filtresi
 * İsteğe bağlı (varsayılan kapalı). 90'ların tüplü televizyonu: tek (mono) küçük hoparlör,
 * bası yok (2 kat yüksek geçiren ~160 Hz), tizi kesik (2 kat alçak geçiren ~5 kHz),
 * kasa rezonansı (~1,1 kHz tepe) ve küçük amfinin yumuşak doyması. RBJ biquad'lar. */
typedef struct { float b0, b1, b2, a1, a2, z1, z2; } Biquad;
static Biquad g_tv[5];
static int    g_tv_acik;

static void bq_kur(Biquad *q, int tur, float f0, float Q, float kazanc_db)
{
    float w = 2.f * 3.14159265f * f0 / MIX_RATE, c = cosf(w), al = sinf(w) / (2.f * Q);
    float A = powf(10.f, kazanc_db / 40.f), b0, b1, b2, a0, a1, a2;
    if (tur == 0) {          /* alçak geçiren */
        b0 = (1 - c) / 2; b1 = 1 - c; b2 = b0; a0 = 1 + al; a1 = -2 * c; a2 = 1 - al;
    } else if (tur == 1) {   /* yüksek geçiren */
        b0 = (1 + c) / 2; b1 = -(1 + c); b2 = b0; a0 = 1 + al; a1 = -2 * c; a2 = 1 - al;
    } else {                 /* tepe */
        b0 = 1 + al * A; b1 = -2 * c; b2 = 1 - al * A; a0 = 1 + al / A; a1 = -2 * c; a2 = 1 - al / A;
    }
    q->b0 = b0 / a0; q->b1 = b1 / a0; q->b2 = b2 / a0; q->a1 = a1 / a0; q->a2 = a2 / a0;
    q->z1 = q->z2 = 0;
}

static inline float bq(Biquad *q, float x)
{
    float y = q->b0 * x + q->z1;
    q->z1 = q->b1 * x - q->a1 * y + q->z2;
    q->z2 = q->b2 * x - q->a2 * y;
    return y;
}

void snd_tv_filtresi(int acik)
{
    if (g_stream) SDL_LockAudioStream(g_stream);
    if (acik && !g_tv_acik) {
        bq_kur(&g_tv[0], 1, 160.f, 0.707f, 0);
        bq_kur(&g_tv[1], 1, 160.f, 0.707f, 0);
        bq_kur(&g_tv[2], 2, 1100.f, 1.2f, 5.f);
        bq_kur(&g_tv[3], 0, 5000.f, 0.707f, 0);
        bq_kur(&g_tv[4], 0, 5000.f, 0.707f, 0);
    }
    g_tv_acik = acik != 0;
    if (g_stream) SDL_UnlockAudioStream(g_stream);
}

static void tv_uygula(float *m, int kare)
{
    for (int f = 0; f < kare; f++) {
        float x = 0.5f * (m[2 * f] + m[2 * f + 1]);          /* mono */
        for (int k = 0; k < 5; k++) x = bq(&g_tv[k], x);
        x *= 1.6f;                                          /* rezonans + bas kaybını dengele */
        x = x / (1.f + 0.6f * fabsf(x));                    /* yumuşak doyma */
        m[2 * f] = m[2 * f + 1] = x;
    }
}

static void update_gain(Buf *b)
{
    float v = b->vol <= -10000 ? 0.f : powf(10.f, b->vol / 2000.f);
    float l = 1.f, r = 1.f;
    if (b->pan < 0) r = b->pan <= -10000 ? 0.f : powf(10.f, b->pan / 2000.f);
    if (b->pan > 0) l = b->pan >= 10000 ? 0.f : powf(10.f, -b->pan / 2000.f);
    b->gain_l = v * l; b->gain_r = v * r;
}

static void SDLCALL mix_cb(void *ud, SDL_AudioStream *st, int additional, int total)
{
    (void)ud; (void)total;
    int frames = additional / (int)(2 * sizeof(float));
    if (frames <= 0) return;
    if (SDL_getenv("DXB_SES_IZ")) {
        static Uint64 t0, top; if (!t0) t0 = SDL_GetTicksNS(); top += frames;
        fprintf(stderr, "[ses] %.3f sn duvar, %.3f sn uretilen, istek %d, toplam %d, kuyruk %d akis %p\n",
                (SDL_GetTicksNS() - t0) / 1e9, top / (double)MIX_RATE, frames, total, SDL_GetAudioStreamQueued(st), (void *)st);
    }
    if (frames * 2 > g_mix_cap) {
        g_mix_cap = frames * 2;
        g_mix = (float *)realloc(g_mix, sizeof(float) * g_mix_cap);
    }
    memset(g_mix, 0, sizeof(float) * frames * 2);
    for (int i = 0; i < MAX_BUF; i++) {
        Buf *b = &g_buf[i];
        if (!b->smp || !b->playing) continue;
        Sample *s = b->smp;
        double step = (double)(b->freq ? b->freq : s->rate) / MIX_RATE;
        for (int f = 0; f < frames; f++) {
            uint32_t p = (uint32_t)b->pos;
            if (p >= s->frames) {
                if (b->looping) { b->pos -= s->frames; p = (uint32_t)b->pos; }
                else { b->playing = 0; b->pos = 0; break; }   /* DSound: sonunda durur, konum başa döner */
            }
            float l = s->pcm[(size_t)p * s->ch];
            float r = s->ch > 1 ? s->pcm[(size_t)p * s->ch + 1] : l;
            g_mix[2 * f] += l * b->gain_l;
            g_mix[2 * f + 1] += r * b->gain_r;
            b->pos += step;
        }
    }
    for (int f = 0; f < frames * 2; f++) g_mix[f] *= g_ana;      /* efekt düzeyi yalnız efektlere */
    mus_render_ekle(g_mix, frames);                               /* yazılım sentezleyici açıksa müzik */
    if (g_tv_acik) tv_uygula(g_mix, frames);
    for (int f = 0; f < frames * 2; f++) g_mix[f] = SDL_clamp(g_mix[f], -1.f, 1.f);
    {   /* sınama: DXB_SES_KAYIT=<dosya> karıştırıcı çıkışını ham float (44,1 kHz stereo) yazar */
        static FILE *kayit; static int bakildi;
        if (!bakildi) { const char *k = getenv("DXB_SES_KAYIT"); bakildi = 1; if (k) kayit = fopen(k, "wb"); }
        if (kayit) { fwrite(g_mix, sizeof(float), (size_t)frames * 2, kayit); fflush(kayit); }
    }
    SDL_PutAudioStreamData(st, g_mix, frames * 2 * (int)sizeof(float));
}

void snd_ana_duzey(int duzey)
{
    if (duzey < 0) duzey = 0;
    if (duzey > 10) duzey = 10;
    /* algıda doğrusal olsun diye karesel eğri */
    g_ana = (duzey / 10.f) * (duzey / 10.f);
}

int snd_init(void)
{
    /* plat_init ve oyunun DirectSoundCreate'i ikisi de çağırır: tek akış açılmalı.
     * (Önceden iki akış açılıyordu; karıştırıcı iki kat hızlı ilerliyordu.) */
    if (g_stream) return 0;
    SDL_AudioSpec spec = { SDL_AUDIO_F32, 2, MIX_RATE };
    g_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, mix_cb, NULL);
    if (!g_stream) { SDL_Log("ses: %s", SDL_GetError()); return -1; }
    SDL_ResumeAudioStreamDevice(g_stream);
    return 0;
}

void snd_shutdown(void)
{
    if (g_stream) SDL_DestroyAudioStream(g_stream);
    g_stream = NULL;
    for (int i = 0; i < MAX_BUF; i++) snd_release(i);
    free(g_mix); g_mix = NULL; g_mix_cap = 0;
}

static void lock(void)   { if (g_stream) SDL_LockAudioStream(g_stream); }
static void unlock(void) { if (g_stream) SDL_UnlockAudioStream(g_stream); }

static int new_slot(Sample *s)
{
    for (int i = 0; i < MAX_BUF; i++) if (!g_buf[i].smp) {
        memset(&g_buf[i], 0, sizeof g_buf[i]);
        g_buf[i].smp = s; s->refs++;
        update_gain(&g_buf[i]);
        return i;
    }
    return -1;
}

static uint32_t rd32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }

int snd_create_wav(const void *data, size_t size)
{
    const uint8_t *d = (const uint8_t *)data;
    if (size < 12 || memcmp(d, "RIFF", 4) || memcmp(d + 8, "WAVE", 4)) return -1;
    int fmt = 0, ch = 0, bits = 0; uint32_t rate = 0;
    const uint8_t *pcm = NULL; uint32_t pcm_len = 0;
    for (size_t i = 12; i + 8 <= size;) {
        uint32_t n = rd32(d + i + 4);
        if (n > size - i - 8) n = (uint32_t)(size - i - 8);
        if (!memcmp(d + i, "fmt ", 4) && n >= 16) {
            fmt = rd16(d + i + 8); ch = rd16(d + i + 10); rate = rd32(d + i + 12); bits = rd16(d + i + 22);
        } else if (!memcmp(d + i, "data", 4)) { pcm = d + i + 8; pcm_len = n; }
        i += 8 + n + (n & 1);
    }
    if (fmt != 1 || !pcm || ch < 1 || ch > 2 || (bits != 8 && bits != 16)) return -1;
    Sample *s = (Sample *)calloc(1, sizeof *s);
    s->ch = ch; s->rate = rate; s->bytes_per_frame = ch * bits / 8;
    s->frames = pcm_len / s->bytes_per_frame;
    s->pcm = (float *)malloc(sizeof(float) * (s->frames * ch + 1));
    for (uint32_t k = 0; k < s->frames * ch; k++)
        s->pcm[k] = bits == 8 ? (pcm[k] - 128) / 128.f : (int16_t)rd16(pcm + 2 * k) / 32768.f;
    lock();
    int id = new_slot(s);
    unlock();
    if (id < 0) { free(s->pcm); free(s); }
    return id;
}

int snd_duplicate(int id)
{
    if (id < 0 || id >= MAX_BUF || !g_buf[id].smp) return -1;
    lock();
    int n = new_slot(g_buf[id].smp);
    if (n >= 0) {   /* DuplicateSoundBuffer ses düzeyi/konum gibi ayarları kopyalar */
        g_buf[n].vol = g_buf[id].vol; g_buf[n].pan = g_buf[id].pan; g_buf[n].freq = g_buf[id].freq;
        update_gain(&g_buf[n]);
    }
    unlock();
    return n;
}

void snd_release(int id)
{
    if (id < 0 || id >= MAX_BUF || !g_buf[id].smp) return;
    lock();
    Sample *s = g_buf[id].smp;
    g_buf[id].smp = NULL; g_buf[id].playing = 0;
    if (--s->refs == 0) { free(s->pcm); free(s); }
    unlock();
}

#define BUF(id) if (id < 0 || id >= MAX_BUF || !g_buf[id].smp) return; Buf *b = &g_buf[id]

void snd_play(int id, uint32_t flags)
{
    BUF(id);
    lock(); b->playing = 1; b->looping = (flags & DSBPLAY_LOOPING) != 0; unlock();
}
void snd_stop(int id) { BUF(id); lock(); b->playing = 0; unlock(); }
void snd_set_position(int id, uint32_t byte_pos)
{
    BUF(id);
    lock(); b->pos = (double)(byte_pos / b->smp->bytes_per_frame); unlock();
}
void snd_set_frequency(int id, uint32_t hz) { BUF(id); lock(); b->freq = hz; unlock(); }
void snd_set_volume(int id, int32_t v) { BUF(id); lock(); b->vol = v; update_gain(b); unlock(); }
void snd_set_pan(int id, int32_t p) { BUF(id); lock(); b->pan = p; update_gain(b); unlock(); }

uint32_t snd_status(int id)
{
    if (id < 0 || id >= MAX_BUF || !g_buf[id].smp) return 0;
    lock();
    uint32_t r = g_buf[id].playing ? (DSBSTATUS_PLAYING | (g_buf[id].looping ? DSBSTATUS_LOOPING : 0)) : 0;
    unlock();
    return r;
}
