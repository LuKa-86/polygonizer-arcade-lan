#ifndef ENG_ACH_HOST_H
#define ENG_ACH_HOST_H
/* RECOMP ACHIEVEMENTS (RecompLauncher), the host's side for the System 21, System 23 and Prop Cycle programs: open once, then once a frame the
 * game's own `achieve` (it reads its RAM and fires events: engine/eng_achieve.h) and the library. Include it in ONE file, outside the saved state.
 * The Ridge Racer and Super 22 engines call the library themselves (raverace/src/rr_main.c, engine/ss22_run.c).
 * report: false for a replay and for every linked copy but the first; the test switch RL_ACH_TEST reports from a replay too. */
#include <stdbool.h>
#include <stdlib.h>
#include "../third_party/rl_achievements/include/rl_achievements.h"   /* by path: no include folder for the whole program, which would compile all the translated code again */
#include "eng_practice.h"
static bool eng_ach_on;
static inline void eng_ach_open(const char *id, bool report)
{
    if (!id || eng_practice_on() || (!report && !getenv("RL_ACH_TEST"))) return;
    rl_ach_set_info(id, POLYGONIZER_VERSION_STR);
    eng_ach_on = rl_ach_init("", NULL, NULL) != 0 || getenv("RL_ACH_TEST");
}
static inline void eng_ach_frame(void (*achieve)(void)) { if (achieve) achieve(); if (eng_ach_on) rl_ach_frame(); }   /* (off: its events go nowhere; it lights the leader lamp too) */
static inline void eng_ach_loaded(void) { if (eng_ach_on) rl_ach_save_loaded(); }   /* unlocks right after a loaded state count as Casual */
static inline void eng_ach_close(void) { if (eng_ach_on) { eng_ach_on = false; rl_ach_shutdown(); } }
#endif
