#ifndef ENG_ACHIEVE_H
#define ENG_ACHIEVE_H
/* RECOMP ACHIEVEMENTS (RecompLauncher), what the Super 22 races share: a game's ss22_game.achieve reads where its race is from its own RAM
 * and calls eng_ach_race each frame; the events' achievements are in packaging/achievements/<id>.json, how each address was found in
 * docs/achievements-checklist.md. */
#include <stdbool.h>
#include "rl_achievements.h"
enum { ENG_ACH_NONE, ENG_ACH_RACING, ENG_ACH_FINISHED, ENG_ACH_OVER };   /* no race; running; over the line; the time ran out */

/* position: 1 = first, 0 = this game has none (or it is not known) */
static inline void eng_ach_race(int state, int position, const char *racing_line)
{
    static int was = -1;
    if (state == was) return;
    if (state == ENG_ACH_RACING) { rl_ach_event("race_start"); rl_ach_presence(racing_line); }
    if (state == ENG_ACH_FINISHED && was == ENG_ACH_RACING) { rl_ach_event("finish"); if (position == 1) rl_ach_event("win"); }
    if (state != ENG_ACH_RACING && (was == ENG_ACH_RACING || was < 0)) rl_ach_presence("Between races");
    was = state;
}
/* once, when the speed passes a mark */
static inline void eng_ach_speed(int kmh, int mark, const char *event)
{
    static int was; if (kmh >= mark && was < mark) rl_ach_event(event); was = kmh;
}
#endif
