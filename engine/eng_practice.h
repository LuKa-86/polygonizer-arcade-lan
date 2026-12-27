/* eng_practice.h -- PRACTICE (launcher > Settings > Practice: no time limit; $POLY_PRACTICE=1): the race clock stops falling. Dirt Dash's rule for every game: a count
 * that fell by no more than `step` since the last frame is put back; a bigger change (a new race, a checkpoint's time) goes through. The games call it from
 * their achievement hook, each frame. While it is on nothing is reported to RecompLauncher (eng_practice_on in the hosts), and the launcher never sets it for a linked game. */
#ifndef ENG_PRACTICE_H
#define ENG_PRACTICE_H
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
static inline bool eng_practice_on(void) { static int on = -1; if (on < 0) { const char *e = getenv("POLY_PRACTICE"); on = e && *e == '1'; } return on != 0; }
/* slot 0..3: which of this game's clocks; step below 0: a clock that counts UP, held once it is past 0 */
static inline void eng_hold(int slot, uint32_t at, int size, int step, uint32_t (*rd)(uint32_t, int), void (*wr)(uint32_t, int, uint32_t))
{
    static uint32_t last[4]; static bool have[4];
    static int log = -1; if (log < 0) { const char *e = getenv("POLY_PRACTICE"); log = e && strstr(e, "log"); }   /* a test: "log" shows the clocks and holds nothing, "1log" does both */
    if (!eng_practice_on() && !log) return;
    const uint32_t v = rd(at, size);
    if (log) { static unsigned n[4]; if (n[slot]++ % 300 == 0) fprintf(stderr, "[CLOCK] %d: frame %u value %X\n", slot, n[slot] - 1, v); if (!eng_practice_on()) return; }
    const int32_t d = (int32_t)(last[slot] - v);
    if (have[slot] && (step > 0 ? d > 0 && d <= step : d < 0 && d >= step && (int32_t)last[slot] > 0)) wr(at, size, last[slot]); else last[slot] = v;
    have[slot] = true;
}
#endif
