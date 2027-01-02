/* Extra feature (not in the original): board packs, see ek_boards.c */
#ifndef DXB_EK_BOARDS_H
#define DXB_EK_BOARDS_H

#define BOARDS_NAME 64

/* Looks for .bds files again; returns how many valid packs were found. */
int         boards_scan(const char *program_dir);
int         boards_count(void);
const char *boards_name(int i);            /* file name without .bds */
int         boards_find(const char *name); /* index, or -1 */
/* Picks the pack to play. NULL, "" or an unknown name: the game's own boards. */
void        boards_select(const char *name);
const char *boards_selected(void);         /* "" for the game's own boards */
/* Name for the settings screen: capitals, spaces for - and _, cut to a short length. */
const char *boards_label(const char *name);

/* File redirection for the picked pack (called by crt_fopen). NULL: not a file we handle. */
int         boards_owns(const char *file);
FILE       *boards_fopen(const char *file, const char *mode);

#endif
