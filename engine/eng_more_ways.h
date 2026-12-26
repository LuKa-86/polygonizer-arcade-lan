/* eng_more_ways.h -- "More ways to play" on a game's File page (header only).
 *
 * RecompLauncher starts a game directly (Polygonizer --game=ID), past the launcher's list of ways to play: party, linked cabinets, windows.
 * The launcher then gives the game N22_MORE_WAYS, a file name; the row writes that file and closes the game, and the launcher, which has
 * been waiting out of sight, comes up on this game's ways. Without N22_MORE_WAYS there is no row. */
#ifndef ENG_MORE_WAYS_H
#define ENG_MORE_WAYS_H
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
static inline bool eng_more_ways(void) { const char *p = getenv("N22_MORE_WAYS"); return p && *p; }
static inline void eng_more_ways_ask(void) { FILE *f = fopen(getenv("N22_MORE_WAYS"), "w"); if (f) { fputs("1\n", f); fclose(f); } }
#endif
