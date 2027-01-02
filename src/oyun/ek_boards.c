/*
 * Extra feature (not in the original): board packs.
 *
 * The original reads its 50 boards from default.bds (20 x 20 bytes each). A pack is another file in
 * the same format, 1 to 50 boards long. Packs are looked for in this order:
 *     <saves>/boards     the player's own packs, and edited copies of the others
 *     <program>/boards   packs that come with DX-Ball RE
 *     <game folder>      any .bds file next to DEFAULT.BDS
 * While a pack is picked, "default.bds" means that pack (the built-in board editor too) and
 * "score.dat" means a high score table of its own: <saves>/boards/<name>.score.dat.
 * With the game's own boards nothing changes. The game's folder is never written to.
 */
#include "oyun.h"
#include "ek_boards.h"
#include <SDL3/SDL.h>
#include <ctype.h>

#define BOARD_BYTES 400
#define MAX_PACKS   64
#define LAST_TILE   22

typedef struct { char name[BOARDS_NAME]; char path[1024]; } Pack;
static Pack g_pack[MAX_PACKS];
static int  g_count;
static char g_selected[BOARDS_NAME];

static const char *user_dir(void)
{
    static char d[1024];
    const char *s = plat_kayit_dizini();
    if (!s) return NULL;
    SDL_snprintf(d, sizeof d, "%sboards", s);
    return d;
}

/* A file the game can play: whole boards only, known tiles only, and something to break on the first one. */
static int valid(const char *path)
{
    static uint8_t b[50 * BOARD_BYTES + 1];
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    size_t n = fread(b, 1, sizeof b, f);
    fclose(f);
    if (n < BOARD_BYTES || n > 50 * BOARD_BYTES || n % BOARD_BYTES) return 0;
    int bricks = 0;
    for (size_t i = 0; i < n; i++) {
        if (b[i] > LAST_TILE) return 0;
        if (i < BOARD_BYTES && b[i] != 0 && b[i] != 2) bricks++;
    }
    return bricks > 0;
}

static SDL_EnumerationResult SDLCALL add(void *ud, const char *dir, const char *file)
{
    (void)ud;
    size_t n = strlen(file), k = strlen(dir);
    if (n < 5 || n - 4 >= BOARDS_NAME || SDL_strcasecmp(file + n - 4, ".bds")) return SDL_ENUM_CONTINUE;
    if (!SDL_strcasecmp(file, "default.bds") || g_count >= MAX_PACKS) return SDL_ENUM_CONTINUE;
    Pack p;
    SDL_snprintf(p.name, sizeof p.name, "%.*s", (int)(n - 4), file);
    SDL_snprintf(p.path, sizeof p.path, "%s%s%s", dir, k && (dir[k - 1] == '/' || dir[k - 1] == '\\') ? "" : "/", file);
    if (boards_find(p.name) >= 0 || !valid(p.path)) return SDL_ENUM_CONTINUE;   /* the first place wins */
    g_pack[g_count++] = p;
    return SDL_ENUM_CONTINUE;
}

static int by_name(const void *a, const void *b) { return SDL_strcasecmp(((const Pack *)a)->name, ((const Pack *)b)->name); }

int boards_scan(const char *program_dir)
{
    char d[1024];
    g_count = 0;
    if (user_dir()) { SDL_CreateDirectory(user_dir()); SDL_EnumerateDirectory(user_dir(), add, NULL); }
    SDL_snprintf(d, sizeof d, "%sboards", program_dir ? program_dir : "");
    SDL_EnumerateDirectory(d, add, NULL);
    static const char *const up[] = { "../../boards", "../boards" };   /* run from the build folder */
    for (int i = 0; i < 2; i++) {
        SDL_snprintf(d, sizeof d, "%s%s", program_dir ? program_dir : "", up[i]);
        SDL_EnumerateDirectory(d, add, NULL);
    }
    SDL_EnumerateDirectory(plat_data_dir(), add, NULL);
    qsort(g_pack, (size_t)g_count, sizeof g_pack[0], by_name);
    return g_count;
}

int boards_count(void) { return g_count; }
const char *boards_name(int i) { return i >= 0 && i < g_count ? g_pack[i].name : ""; }

int boards_find(const char *name)
{
    for (int i = 0; name && *name && i < g_count; i++) if (!SDL_strcasecmp(g_pack[i].name, name)) return i;
    return -1;
}

void boards_select(const char *name)
{
    int i = boards_find(name);
    SDL_strlcpy(g_selected, i < 0 ? "" : g_pack[i].name, sizeof g_selected);
}

const char *boards_selected(void) { return g_selected; }

const char *boards_label(const char *name)
{
    static char s[20];
    size_t n = 0;
    for (; *name && n < sizeof s - 1; name++) {
        unsigned char c = (unsigned char)*name;
        if (c >= 0x80) { if ((c & 0xC0) == 0xC0) s[n++] = '?'; continue; }
        s[n++] = c == '-' || c == '_' ? ' ' : (char)toupper(c);
    }
    s[n] = 0;
    return s;
}

int boards_owns(const char *file)
{
    return g_selected[0] && (!SDL_strcasecmp(file, "default.bds") || !SDL_strcasecmp(file, "score.dat"));
}

FILE *boards_fopen(const char *file, const char *mode)
{
    char p[1200];
    int score = !SDL_strcasecmp(file, "score.dat"), i = boards_find(g_selected);
    const char *dir = user_dir();
    if (!dir || i < 0) return NULL;
    if (!score && mode[0] == 'r') return fopen(g_pack[i].path, mode);
    SDL_CreateDirectory(dir);
    SDL_snprintf(p, sizeof p, "%s/%s%s", dir, g_pack[i].name, score ? ".score.dat" : ".bds");
    if (!score) SDL_strlcpy(g_pack[i].path, p, sizeof g_pack[i].path);   /* from now on the edited copy */
    return fopen(p, mode);
}
