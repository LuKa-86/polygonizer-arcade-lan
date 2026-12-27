/* s21_ach.h -- Solvalou's RECOMP ACHIEVEMENTS (docs/achievements-checklist.md; the list: packaging/achievements/solvalou.json). Found 2026-12-26 in a
 * recorded session, shared RAM: 0x900000 the screen (0x4 title, 0x8 ranking, 0xC demo, 0x14 start, 0x18 play, 0x1C continue?), 0x90001E the score / 10
 * (a continue keeps it). */
#include "eng_ach_s21.h"
#define S21_ACH_ID "solvalou"
static void s21_achieve(void)
{
    static int was, score[4], continued; const int st = (int)s21_m(0x900000, 2);
    const bool in = st == 0x18 || st == 0x1C, before = was == 0x18 || was == 0x1C;
    if (in && !before) { continued = 0; rl_ach_event("game_start"); rl_ach_presence("Flying the Solvalou"); }
    if (!in && before) rl_ach_presence("Title screen");
    if (st == 0x1C) continued = 1;
    if (st == 0x18) {
        const int sc = (int)s21_m(0x90001E, 4);
        eng_ach_mark(&score[0], sc, 2000, "score_20000"); eng_ach_mark(&score[1], sc, 5000, "score_50000"); eng_ach_mark(&score[2], sc, 10000, "score_100000");
        if (!continued) eng_ach_mark(&score[3], sc, 7500, "one_credit_75000"); else score[3] = 0;
    }
    was = st;
}
