#include "mem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* DX-Ball v1.09 (19.12.1998) DXBALL.EXE */
#define EXE_SIZE   104448
#define RDATA_OFS  0x13c00   /* dosyada .rdata */
#define RDATA_LEN  0x1000
#define DATA_OFS   0x14c00   /* dosyada .data (ilk değerli kısım) */
#define DATA_LEN   0x4800
static const char *EXE_SHA256 = "191c113582e1f31016a158d40372fa21ea68d9348bf847bbfbc8e7c7bdfe195f";

static uint8_t g_store[IMG_SIZE + 16];
uint8_t *g_img;
void    *g_pslot[IMG_SIZE / 4];
static char g_err[256];

const char *mem_error(void) { return g_err; }

/* ---- küçük SHA-256 (yalnız doğrulama için) ---- */
typedef struct { uint32_t h[8]; uint64_t n; uint8_t b[64]; size_t k; } Sha;
static const uint32_t K[64] = {
 0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
 0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
 0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
 0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
 0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
 0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
 0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
 0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
#define ROR(x,n) (((x) >> (n)) | ((x) << (32 - (n))))
static void sha_blk(Sha *s, const uint8_t *p)
{
    uint32_t w[64], a, b, c, d, e, f, g, h;
    for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[4*i] << 24 | p[4*i+1] << 16 | p[4*i+2] << 8 | p[4*i+3];
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = ROR(w[i-15],7) ^ ROR(w[i-15],18) ^ (w[i-15] >> 3);
        uint32_t s1 = ROR(w[i-2],17) ^ ROR(w[i-2],19) ^ (w[i-2] >> 10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    a=s->h[0]; b=s->h[1]; c=s->h[2]; d=s->h[3]; e=s->h[4]; f=s->h[5]; g=s->h[6]; h=s->h[7];
    for (int i = 0; i < 64; i++) {
        uint32_t t1 = h + (ROR(e,6) ^ ROR(e,11) ^ ROR(e,25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
        uint32_t t2 = (ROR(a,2) ^ ROR(a,13) ^ ROR(a,22)) + ((a & b) ^ (a & c) ^ (b & c));
        h=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
    }
    s->h[0]+=a; s->h[1]+=b; s->h[2]+=c; s->h[3]+=d; s->h[4]+=e; s->h[5]+=f; s->h[6]+=g; s->h[7]+=h;
}
void mem_sha256_hex(const uint8_t *d, size_t n, char out[65])
{
    Sha s = {{0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19}, 0, {0}, 0};
    size_t i = 0;
    for (; i + 64 <= n; i += 64) sha_blk(&s, d + i);
    uint8_t t[128] = {0}; size_t r = n - i;
    memcpy(t, d + i, r); t[r] = 0x80;
    size_t L = r < 56 ? 64 : 128; uint64_t bits = (uint64_t)n * 8;
    for (int k = 0; k < 8; k++) t[L - 1 - k] = (uint8_t)(bits >> (8 * k));
    sha_blk(&s, t); if (L == 128) sha_blk(&s, t + 64);
    for (int k = 0; k < 8; k++) sprintf(out + 8 * k, "%08x", s.h[k]);
}

/* Eski sürümler: oyuncunun EXE'sinden 1.09 veri görüntüsünü kuran fark tabloları
 * (araclar/fark_uret.py). Pakete oyun dosyası girmez; tabloda yalnız 1.09'da olup
 * eski EXE'de bulunmayan birkaç yüz bayt (adres tabloları, sabitler, sürüm metni) var. */
#include "fark_107.h"
static const char *IMG_SHA256 = "f4b780a9a231262986717eb28e50406b76d25594a4c43805138a559c988fd727";
typedef struct { const char *ad; long boy; const char *sha; const unsigned char *tablo; } EskiSurum;
static const EskiSurum ESKI[] = {
    { "1.07", FARK_107_BOY, FARK_107_SHA, FARK_107 },
};
static const char *g_surum = "1.09";
const char *mem_surum(void) { return g_surum; }

int mem_exe_tanidik_boy(long boy)
{
    if (boy == EXE_SIZE) return 1;
    for (size_t i = 0; i < sizeof ESKI / sizeof ESKI[0]; i++) if (ESKI[i].boy == boy) return 1;
    return 0;
}

/* tabloyu uygula: 0x01 kaynak(u32) uzunluk(u16) kopya, 0x02 uzunluk(u16) bayt, 0x00 son */
static int fark_uygula(const uint8_t *eski, size_t n, const unsigned char *t, uint8_t *hedef, size_t hn)
{
    size_t o = 0;
    for (;;) {
        unsigned op = *t++;
        if (op == 0) return o == hn;
        if (op == 1) {
            uint32_t k = t[0] | t[1] << 8 | t[2] << 16 | (uint32_t)t[3] << 24; unsigned L = t[4] | t[5] << 8; t += 6;
            if (k + L > n || o + L > hn) return 0;
            memcpy(hedef + o, eski + k, L); o += L;
        } else if (op == 2) {
            unsigned L = t[0] | t[1] << 8; t += 2;
            if (o + L > hn) return 0;
            memcpy(hedef + o, t, L); t += L; o += L;
        } else return 0;
    }
}

/* bellekteki bir DXBALL.EXE'nin desteklenen sürümünü bulur (yüklemeden); tanınmazsa NULL */
const char *mem_exe_surum_bul(const uint8_t *d, size_t n)
{
    char h[65];
    if (!mem_exe_tanidik_boy((long)n)) return NULL;
    mem_sha256_hex(d, n, h);
    if (n == EXE_SIZE && !strcmp(h, EXE_SHA256)) return "1.09";
    for (size_t i = 0; i < sizeof ESKI / sizeof ESKI[0]; i++)
        if ((long)n == ESKI[i].boy && !strcmp(h, ESKI[i].sha)) return ESKI[i].ad;
    return NULL;
}

int mem_load_exe(const char *path)
{
    enum { AZAMI = 1 << 20, GORUNTU = RDATA_LEN + DATA_LEN };
    g_img = (uint8_t *)(((uintptr_t)g_store + 15) & ~(uintptr_t)15);
    FILE *f = fopen(path, "rb");
    if (!f) { snprintf(g_err, sizeof g_err, "%s acilamadi", path); return -1; }
    uint8_t *d = (uint8_t *)malloc(AZAMI);
    size_t n = d ? fread(d, 1, AZAMI, f) : 0;
    fclose(f);
    if (!mem_exe_tanidik_boy((long)n)) {
        free(d);
        snprintf(g_err, sizeof g_err, "DXBALL.EXE taninmadi (boy %zu); desteklenen surumler 1.07 ve 1.09", n);
        return -2;
    }
    char h[65]; mem_sha256_hex(d, n, h);
    uint8_t *gor = (uint8_t *)malloc(GORUNTU);
    int tamam = 0;
    if (n == EXE_SIZE && !strcmp(h, EXE_SHA256)) {
        memcpy(gor, d + RDATA_OFS, GORUNTU);           /* .rdata ve .data dosyada bitişik */
        g_surum = "1.09"; tamam = 1;
    } else {
        for (size_t i = 0; i < sizeof ESKI / sizeof ESKI[0] && !tamam; i++) {
            if ((long)n != ESKI[i].boy || strcmp(h, ESKI[i].sha)) continue;
            char hg[65];
            if (fark_uygula(d, n, ESKI[i].tablo, gor, GORUNTU)) {
                mem_sha256_hex(gor, GORUNTU, hg);
                if (!strcmp(hg, IMG_SHA256)) { g_surum = ESKI[i].ad; tamam = 1; }
            }
        }
    }
    free(d);
    if (!tamam) {
        free(gor);
        snprintf(g_err, sizeof g_err, "DXBALL.EXE taninmadi (SHA-256 %.16s...); desteklenen surumler 1.07 ve 1.09", h);
        return -3;
    }
    memset(g_img, 0, IMG_SIZE);
    memcpy(g_img, gor, GORUNTU);
    memset(g_pslot, 0, sizeof g_pslot);
    free(gor);
    return 0;
}
