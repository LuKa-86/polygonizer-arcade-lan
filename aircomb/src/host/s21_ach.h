/* s21_ach.h -- Air Combat's RECOMP ACHIEVEMENTS (docs/achievements-checklist.md; the list: packaging/achievements/aircomb.json). Found 2026-12-30 in the lifted
 * code and scripted games: the game's step 0x9002B0 (0x44 flying, 0x48..0x60 a plane lost or the time up, 0x64 the results), the missions done 0x100432 (5C82: one
 * more when a target is down; 6 = the level is done), the level 0x100430 (0 Cadet, 1 Captain, 2 Ace). */
#include "eng_ach_s21.h"
#define S21_ACH_ID "aircomb"
static void s21_achieve(void)
{
    static int was, m1, m3, m6; const int step = (int)s21_m(0x9002B0, 2), done = (int)s21_m(0x100432, 2);
    const bool in = step >= 0x44 && step <= 0x64, before = was >= 0x44 && was <= 0x64;
    eng_hold(0, 0x9002CC, 2, 1, s21_m, s21_ach_poke);   /* practice: the clock stands still */
    if (in && !before) { m1 = m3 = m6 = done; rl_ach_event("game_start"); rl_ach_presence("On a mission"); }
    if (in) { eng_ach_mark(&m1, done, 1, "mission_1"); eng_ach_mark(&m3, done, 3, "mission_3"); if (done >= 6 && m6 < 6) { const int lv = (int)s21_m(0x100430, 2); rl_ach_event("level_done"); if (lv >= 1) rl_ach_event("captain_done"); if (lv >= 2) rl_ach_event("ace_done"); } m6 = done; }
    if (!in && before) rl_ach_presence("Title screen");
    was = step;
}
