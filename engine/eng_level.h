/* THE SAME LOUDNESS IN EVERY GAME (our fork; launcher Settings > Picture and sound for all games): $POLY_LEVEL = this game's level in percent, measured
 * against the others and set by the launcher just before it starts the game. Not set (the switch off, or no launcher) = the game as it always was. */
#ifndef ENG_LEVEL_H
#define ENG_LEVEL_H
#include <stdlib.h>
static inline double eng_level(void) { const char *e = getenv("POLY_LEVEL"); const double v = e ? atof(e) / 100.0 : 1.0; return v > 0.05 && v <= 4.0 ? v : 1.0; }
#endif
