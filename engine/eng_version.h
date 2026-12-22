/* eng_version.h -- the release number where a player can see it: on the window's title and in the Esc menu. POLYGONIZER_VERSION_STR comes from
 * packaging/windows/version.cmake, which gives it to the few files that include this. Only the window's title: the link's "Find cabinets" compares
 * the game's own title between PCs, so that one stays as it is. */
#ifndef ENG_VERSION_H
#define ENG_VERSION_H
#include <stdio.h>
#define ENG_VERSION "v" POLYGONIZER_VERSION_STR
static inline const char *eng_version_title(const char *t) { static char b[800]; snprintf(b, sizeof b, "%s  " ENG_VERSION, t); return b; }
#endif
