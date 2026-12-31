/* s21_ach.h -- Cyber Sled's RECOMP ACHIEVEMENTS (docs/achievements-checklist.md; the list: packaging/achievements/cybsled.json). Found 2026-12-30 in the lifted
 * code and scripted games: the game's step 0x100900 (0x0B..0x16 the Training & Practice course, 0x1F..0x32 the battle against the computer, 0 in the attract), the
 * rounds won 0x901D20 (F6A4: every enemy destroyed; the training has 3, the battle 6). */
#include "eng_ach_s21.h"
#define S21_ACH_ID "cybsled"
static void s21_achieve(void)
{
    static int was, r1, r3, t3, b6; const int step = (int)s21_m(0x100900, 2), won = (int)s21_m(0x901D20, 2);
    const int in = step >= 0x0B && step <= 0x16 ? 1 : step >= 0x1F && step <= 0x32 ? 2 : 0;
    eng_hold(0, 0x901900, 2, 1, s21_m, s21_ach_poke);   /* practice: the clock stands still */
    if (in && in != was) { r1 = r3 = t3 = b6 = won; rl_ach_event("game_start"); rl_ach_presence(in == 1 ? "On the training course" : "In battle"); }
    if (in) eng_ach_mark(&r1, won, 1, "round_1");
    if (in == 1) eng_ach_mark(&t3, won, 3, "training_done");
    if (in == 2) { eng_ach_mark(&r3, won, 3, "battle_3"); eng_ach_mark(&b6, won, 6, "battle_done"); }
    if (!in && was) rl_ach_presence("Title screen");
    was = in;
}
