#include "crt.h"
#include "plat.h"
#include "ek_boards.h"

static uint32_t g_seed = 1;

void crt_srand(uint32_t seed) { g_seed = seed; }

int crt_rand(void)
{
    g_seed = g_seed * 214013u + 2531011u;
    return (int)((g_seed >> 16) & 0x7fff);
}

int32_t crt_ftol(double x) { return (int32_t)x; }

static char *conv(uint32_t v, char *buf, int radix, int neg)
{
    char tmp[40]; int n = 0;
    if (radix < 2 || radix > 36) { buf[0] = 0; return buf; }
    do { int d = (int)(v % (uint32_t)radix); tmp[n++] = (char)(d < 10 ? '0' + d : 'a' + d - 10); v /= (uint32_t)radix; } while (v);
    char *p = buf;
    if (neg) *p++ = '-';
    while (n) *p++ = tmp[--n];
    *p = 0;
    return buf;
}

char *crt_itoa(int value, char *buf, int radix)
{
    if (radix == 10 && value < 0) return conv((uint32_t)(-(int64_t)value), buf, radix, 1);
    return conv((uint32_t)value, buf, radix, 0);
}

char *crt_ultoa(uint32_t value, char *buf, int radix) { return conv(value, buf, radix, 0); }

static int is_save_file(const char *name)
{
    const char *b = strrchr(name, '\\');
    const char *c = strrchr(name, '/');
    if (c > b) b = c;
    b = b ? b + 1 : name;
    /* Oyunun yazdığı dosyalar: score.dat ve bölüm (*.bds) dosyaları */
    size_t n = strlen(b);
    return (n >= 9 && !strcmp(b + n - 9, "score.dat")) || (n >= 4 && (!strcmp(b + n - 4, ".bds") || !strcmp(b + n - 4, ".BDS")));
}

FILE *crt_fopen(const char *name, const char *mode)
{
    const char *b = name;
    if (!strncmp(b, "..\\", 3)) b += 3;
    if (boards_owns(b)) return boards_fopen(b, mode);   /* extra: a board pack and its own scores */
    if (is_save_file(b)) return plat_fopen_save(b, mode);
    return plat_fopen(b, mode);
}

int crt_access(const char *name, int mode)
{
    (void)mode;
    FILE *f = crt_fopen(name, "rb");
    if (!f) return -1;
    fclose(f);
    return 0;
}
