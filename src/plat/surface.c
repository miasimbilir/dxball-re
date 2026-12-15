/* 8 bitlik yüzeyler ve DirectDraw Blt/BltFast anlamları (SDL'den bağımsız). */
#include "plat.h"
#include <stdlib.h>
#include <string.h>

DDSurf *dds_create(int w, int h)
{
    DDSurf *s = (DDSurf *)calloc(1, sizeof *s);
    if (!s) return NULL;
    s->w = w; s->h = h; s->pitch = w;
    s->px = (uint8_t *)calloc((size_t)w * h, 1);
    if (!s->px) { free(s); return NULL; }
    return s;
}

void dds_free(DDSurf *s)
{
    if (!s) return;
    free(s->px);
    free(s);
}

void dds_set_colorkey(DDSurf *s, int index)
{
    if (index < 0) { s->has_ck = 0; return; }
    s->has_ck = 1; s->ck = (uint8_t)index;
}

static void full_rect(const DDSurf *s, DDRect *r) { r->left = 0; r->top = 0; r->right = s->w; r->bottom = s->h; }

static int rect_ok(const DDSurf *s, const DDRect *r)
{
    return r->left >= 0 && r->top >= 0 && r->right <= s->w && r->bottom <= s->h &&
           r->left < r->right && r->top < r->bottom;
}

static void copy_rows(DDSurf *dst, int dx, int dy, DDSurf *src, int sx, int sy, int w, int h, int key, uint8_t ck)
{
    for (int y = 0; y < h; y++) {
        uint8_t *d = dst->px + (size_t)(dy + y) * dst->pitch + dx;
        const uint8_t *s = src->px + (size_t)(sy + y) * src->pitch + sx;
        if (!key) { memmove(d, s, (size_t)w); continue; }
        for (int x = 0; x < w; x++) if (s[x] != ck) d[x] = s[x];
    }
}

int dds_blt(DDSurf *dst, const DDRect *drect, DDSurf *src, const DDRect *srect, uint32_t flags, uint8_t fill)
{
    DDRect d, s;
    if (drect) d = *drect; else full_rect(dst, &d);
    if (!rect_ok(dst, &d)) return DDERR_INVALIDRECT;

    if (flags & DDBLT_COLORFILL) {
        for (int y = d.top; y < d.bottom; y++)
            memset(dst->px + (size_t)y * dst->pitch + d.left, fill, (size_t)(d.right - d.left));
        return DD_OK;
    }
    if (!src) return DDERR_INVALIDRECT;
    if (srect) s = *srect; else full_rect(src, &s);
    if (!rect_ok(src, &s)) return DDERR_INVALIDRECT;

    int key = (flags & DDBLT_KEYSRC) && src->has_ck;
    int dw = d.right - d.left, dh = d.bottom - d.top;
    int sw = s.right - s.left, sh = s.bottom - s.top;
    if (dw == sw && dh == sh) {
        copy_rows(dst, d.left, d.top, src, s.left, s.top, dw, dh, key, src->ck);
        return DD_OK;
    }
    /* Ölçekli kopya: en yakın komşu (DirectDraw'ın yazılım yolu da böyleydi). */
    for (int y = 0; y < dh; y++) {
        int sy = s.top + (int)((int64_t)y * sh / dh);
        uint8_t *dp = dst->px + (size_t)(d.top + y) * dst->pitch + d.left;
        const uint8_t *sp = src->px + (size_t)sy * src->pitch + s.left;
        for (int x = 0; x < dw; x++) {
            uint8_t c = sp[(int64_t)x * sw / dw];
            if (!key || c != src->ck) dp[x] = c;
        }
    }
    return DD_OK;
}

int dds_bltfast(DDSurf *dst, int x, int y, DDSurf *src, const DDRect *srect, uint32_t flags)
{
    DDRect s;
    if (srect) s = *srect; else full_rect(src, &s);
    if (!rect_ok(src, &s)) return DDERR_INVALIDRECT;
    DDRect d = { x, y, x + (s.right - s.left), y + (s.bottom - s.top) };
    if (!rect_ok(dst, &d)) return DDERR_INVALIDRECT;
    if (flags & DDBLTFAST_DESTCOLORKEY) {
        /* Hedef anahtarı: yalnızca hedefte anahtar renk olan yerlere yaz. */
        for (int yy = 0; yy < d.bottom - d.top; yy++) {
            uint8_t *dp = dst->px + (size_t)(d.top + yy) * dst->pitch + d.left;
            const uint8_t *sp = src->px + (size_t)(s.top + yy) * src->pitch + s.left;
            for (int xx = 0; xx < d.right - d.left; xx++) if (dp[xx] == dst->ck) dp[xx] = sp[xx];
        }
        return DD_OK;
    }
    copy_rows(dst, d.left, d.top, src, s.left, s.top, d.right - d.left, d.bottom - d.top,
              (flags & DDBLTFAST_SRCCOLORKEY) && src->has_ck, src->ck);
    return DD_OK;
}

int dds_blt_clipped(DDSurf *dst, const DDRect *drect, DDSurf *src, const DDRect *srect, uint32_t flags)
{
    DDRect d, s;
    if (drect) d = *drect; else full_rect(dst, &d);
    if (src) { if (srect) s = *srect; else full_rect(src, &s); }
    else return dds_blt(dst, drect, NULL, NULL, flags, 0);
    /* Yalnız ölçeksiz kopyada kırpma yapılır (oyunun pencere kipinde gereken bu). */
    if (d.right - d.left == s.right - s.left && d.bottom - d.top == s.bottom - s.top) {
        if (d.left < 0) { s.left -= d.left; d.left = 0; }
        if (d.top < 0) { s.top -= d.top; d.top = 0; }
        if (d.right > dst->w) { s.right -= d.right - dst->w; d.right = dst->w; }
        if (d.bottom > dst->h) { s.bottom -= d.bottom - dst->h; d.bottom = dst->h; }
        if (d.left >= d.right || d.top >= d.bottom) return DD_OK;
    }
    return dds_blt(dst, &d, src, &s, flags, 0);
}
