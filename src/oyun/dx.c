#include "dx.h"

static int g_dd_tag, g_pal_tag, g_clip_tag;
static DDSurf *g_back;

void *dx_ddraw(void)   { return &g_dd_tag; }
void *dx_palette(void) { return &g_pal_tag; }
void *dx_clipper(void) { return &g_clip_tag; }

DDSurf *dx_back(void)
{
    if (!g_back) g_back = dds_create(PLAT_W, PLAT_H);
    return g_back;
}

void dx_flip(void)
{
    DDSurf *p = plat_screen(), *b = dx_back();
    uint8_t *t = p->px; p->px = b->px; b->px = t;
    plat_present();
}

void dx_present(void) { plat_present(); }
