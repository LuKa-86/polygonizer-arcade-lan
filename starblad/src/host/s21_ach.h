/* s21_ach.h -- Starblade's RECOMP ACHIEVEMENTS (docs/achievements-checklist.md; the list: packaging/achievements/starblad.json). Found 2026-12-26 in a
 * recorded game: 0x10E00B the screen (0 title, 2 play, 7 continue, 5 game over), 0x10E0B2 the score / 10, 0x10E095 the scene (1 the fleet, 3 the
 * jump to hyperspace, 6-9 the asteroids, 10 up the fortress; 0 again after 0x1D: the second mission). */
#include "eng_ach_s21.h"
#define S21_ACH_ID "starblad"
static void s21_achieve(void)
{
    static int was, score[3], scene[2], at; const int st = (int)s21_m(0x10E00B, 1);
    if (st == 2 && was != 2 && was != 7) { rl_ach_event("game_start"); rl_ach_presence("Flying the mission"); }
    if (st != 2 && st != 7 && (was == 2 || was == 7)) rl_ach_presence("Title screen");
    if (st == 2) {
        const int sc = (int)s21_m(0x10E0B2, 4), sn = (int)s21_m(0x10E095, 1);
        eng_ach_mark(&score[0], sc, 2500, "score_25000"); eng_ach_mark(&score[1], sc, 5000, "score_50000"); eng_ach_mark(&score[2], sc, 10000, "score_100000");
        eng_ach_mark(&scene[0], sn, 3, "hyperspace"); eng_ach_mark(&scene[1], sn, 10, "asteroids");
        if (at >= 0x1C && sn < 3) rl_ach_event("mission_1");
        at = sn;
    }
    if (st != 2 && st != 7) at = 0;
    was = st;
}
