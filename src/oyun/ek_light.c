/*
 * Extra feature (not in the original, off by default): ball light.
 *
 * The board gets slightly darker and the things that glow light up the bricks around them: balls, the
 * fireball, explosions, laser shots and falling capsules. For every point of a coarse light map, rays are traced to
 * each light through the 20 x 20 brick grid, so bricks throw shadows and the light changes as they
 * break. Only the picture changes: the game's own state is read, never written.
 */
#include "oyun.h"
#include "ek_light.h"
#include <math.h>

#define CELL 4                              /* one light map point per 4 x 4 pixels */
#define LW (PLAT_W / CELL)
#define LH (PLAT_H / CELL)
#define MAX_LIGHTS 24
#define TOP_BAR 32                          /* score and lives stay fully lit */
#define AMBIENT 0.82f                       /* bricks away from any light: close to the original look */
#define MAX_LIGHT 0.9f

typedef struct { float x, y, radius, r, g, b; } Light;

static int      g_on, g_shown;
static uint16_t g_map[LH][LW][3];           /* 256 = the original brightness */
static Light    g_light[MAX_LIGHTS];
static int      g_lights;
static uint8_t  g_solid[20][20];

void light_enable(int on) { g_on = on; }

static void add_light(float x, float y, float radius, float power, float r, float g, float b)
{
    if (g_lights >= MAX_LIGHTS || power <= 0) return;
    Light l = { x, y, radius, r * power, g * power, b * power };
    g_light[g_lights++] = l;
}

static void collect(void)
{
    g_lights = 0;
    for (DXTop *t = (DXTop *)PSLOT(0x431c24); t; t = t->next) {
        if (t->sprite == 0x3d) add_light(t->x + 7.f, t->y + 7.f, 230, 1.15f, 1.0f, .55f, .20f);   /* fireball */
        else                   add_light(t->x + 5.f, t->y + 5.f, 200, 1.00f, 1.0f, .93f, .78f);
    }
    for (P4Mermi *m = (P4Mermi *)PSLOT(0x42cddc); m; m = m->sonraki)
        add_light(m->x + 2.f, m->y + 4.f, 80, .70f, 1.0f, .85f, .35f);
    for (P4Kivilcim *k = (P4Kivilcim *)PSLOT(0x42cdbc); k; k = k->sonraki)
        add_light(k->x + 15.f, k->y + 15.f, 170, .95f * (1 - k->kare / 22.f), 1.0f, .60f, .25f);
    for (P4Anim *a = (P4Anim *)PSLOT(0x42cbfc); a; a = a->sonraki)
        if (a->tur == 1) add_light(a->x + 15.f, a->y + 7.f, 130, .75f * a->sayac / 8.f, 1.0f, .60f, .25f);
    for (P4Kapsul *k = (P4Kapsul *)PSLOT(0x431c54); k; k = k->sonraki)
        add_light(k->x + 15.f, k->y + 7.f, 55, .60f, 1.0f, 1.0f, 1.0f);

    for (int y = 0; y < 20; y++)
        for (int x = 0; x < 20; x++) {
            uint8_t v = D8(0x42ca60 + x + y * 20);
            g_solid[y][x] = v != 0 && v != 7;   /* 7: hidden brick, its shadow would give it away */
        }
}

/* Is the way from (x0,y0) to (x1,y1) free? The bricks both ends are in don't count. */
static int clear_path(float x0, float y0, float x1, float y1)
{
    float ax = (x0 - 20) / 30, ay = (y0 - 50) / 15, bx = (x1 - 20) / 30, by = (y1 - 50) / 15;
    int cx = (int)floorf(ax), cy = (int)floorf(ay), ex = (int)floorf(bx), ey = (int)floorf(by);
    float dx = bx - ax, dy = by - ay;
    int sx = dx > 0 ? 1 : -1, sy = dy > 0 ? 1 : -1;
    float stepx = dx != 0 ? fabsf(1 / dx) : 1e9f, stepy = dy != 0 ? fabsf(1 / dy) : 1e9f;
    float tx = dx != 0 ? (dx > 0 ? cx + 1 - ax : ax - cx) * stepx : 1e9f;
    float ty = dy != 0 ? (dy > 0 ? cy + 1 - ay : ay - cy) * stepy : 1e9f;
    for (int n = 0; n < 64 && (cx != ex || cy != ey); n++) {
        if (tx < ty) { cx += sx; tx += stepx; } else { cy += sy; ty += stepy; }
        if (cx == ex && cy == ey) return 1;
        if (cx >= 0 && cx < 20 && cy >= 0 && cy < 20 && g_solid[cy][cx]) return 0;
        if (tx > 1 && ty > 1) return 1;
    }
    return 1;
}

/* Rays from one point to three points across the light (soft shadow edges): 0..3 get through. */
static int rays(const Light *l, float px, float py)
{
    float dx = l->x - px, dy = l->y - py, d = sqrtf(dx * dx + dy * dy) + .001f;
    float ox = -dy / d * 5, oy = dx / d * 5;
    return clear_path(px, py, l->x, l->y) + clear_path(px, py, l->x + ox, l->y + oy) + clear_path(px, py, l->x - ox, l->y - oy);
}

/* A brick is lit evenly: by the best lit point of its face. */
static int brick_rays(const Light *l, int c, int r)
{
    int best = 0;
    for (int i = 0; i < 9 && best < 3; i++) {
        int n = rays(l, 20 + c * 30 + 2 + 13.f * (i % 3), 50 + r * 15 + 2 + 5.5f * (i / 3));
        if (n > best) best = n;
    }
    return best;
}

static void trace(void)
{
    static float sum[LH][LW][3];
    memset(sum, 0, sizeof sum);
    for (int i = 0; i < g_lights; i++) {
        const Light *l = &g_light[i];
        int x0 = (int)((l->x - l->radius) / CELL), x1 = (int)((l->x + l->radius) / CELL);
        int y0 = (int)((l->y - l->radius) / CELL), y1 = (int)((l->y + l->radius) / CELL);
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 > LW - 1) x1 = LW - 1;
        if (y1 > LH - 1) y1 = LH - 1;
        int8_t brick[20][20];
        memset(brick, -1, sizeof brick);
        for (int y = y0; y <= y1; y++)
            for (int x = x0; x <= x1; x++) {
                float px = x * CELL + CELL / 2.f, py = y * CELL + CELL / 2.f;
                float dx = l->x - px, dy = l->y - py, d2 = dx * dx + dy * dy;
                float f = 1 - d2 / (l->radius * l->radius);
                if (f <= 0) continue;
                f *= f;
                int c = (int)floorf((px - 20) / 30), r = (int)floorf((py - 50) / 15), seen;
                if (c >= 0 && c < 20 && r >= 0 && r < 20 && g_solid[r][c]) {
                    if (brick[r][c] < 0) brick[r][c] = (int8_t)brick_rays(l, c, r);
                    seen = brick[r][c];
                } else seen = rays(l, px, py);
                if (!seen) continue;
                f *= seen / 3.f;
                sum[y][x][0] += l->r * f; sum[y][x][1] += l->g * f; sum[y][x][2] += l->b * f;
            }
    }
    for (int y = 0; y < LH; y++)
        for (int x = 0; x < LW; x++) {
            float *s = sum[y][x], top = s[0] > s[1] ? s[0] : s[1];
            if (s[2] > top) top = s[2];
            if (top > MAX_LIGHT) for (int c = 0; c < 3; c++) s[c] *= MAX_LIGHT / top;   /* keeps the colour */
            for (int c = 0; c < 3; c++) {
                float t = (y * CELL - (TOP_BAR - 8)) / 24.f;   /* the top bar fades into the board */
                t = t < 0 ? 0 : t > 1 ? 1 : t;
                float v = 1 + (AMBIENT + sum[y][x][c] - 1) * t;
                g_map[y][x][c] = (uint16_t)(v * 256);
            }
        }
}

void light_frame(void)
{
    if (!g_on || D32(0x431fd0) != 1) {
        if (g_shown) { plat_set_light_map(NULL, 0, 0); g_shown = 0; }
        return;
    }
    if (D32(0x431fc8) == 0 || D32(0x431fc4) == 1) { collect(); trace(); }   /* leaving the board: keep the last light map */
    plat_set_light_map(&g_map[0][0][0], LW, LH);
    g_shown = 1;
}
