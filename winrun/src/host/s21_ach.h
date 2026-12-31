/* s21_ach.h -- the three Winning Runs' RECOMP ACHIEVEMENTS (docs/achievements-checklist.md; the lists: packaging/achievements/winrun*.json). Found 2026-12-30 in
 * recorded sessions and the lifted code (master bus). The game's step: 0x10022E (Winning Run 0x24 the Grand Prix, 0x28 over the line, B632; Suzuka 0x28 and 0x2C,
 * E394-E4F0) or 0x101300 ('91: 8 the race, 9 the result, 0x1F out of time). The practice lap has steps of its own: it is no race. Speed: 0x10005E, 18 a km/h (18.7
 * in '91). Place - 1: 0x600008; Suzuka and '91 count only the linked cabinets there (alone it is 1 of 1), so only Winning Run has a win. */
#include "eng_ach_s21.h"
#define S21_ACH_ID WR_ID
static void s21_achieve(void)
{
#if WR_SET_N == 2
    enum { RACE = 8, DONE = 9 }; const int step = (int)s21_m(0x101300, 2), kmh = (int)s21_m(0x10005E, 2) * 10 / 187, top = 250;
#else
    enum { RACE = WR_SET_N == 0 ? 0x24 : 0x28, DONE = RACE + 4 };
    const int step = (int)s21_m(0x10022E, 2), kmh = (int)s21_m(0x10005E, 2) / 18, top = WR_SET_N == 0 ? 180 : 250;
#endif
    const int place = WR_SET_N == 0 ? (int)s21_m(0x600008, 2) + 1 : 0;
    eng_ach_race(step == RACE ? ENG_ACH_RACING : step == DONE ? ENG_ACH_FINISHED : ENG_ACH_NONE, place, "Racing in the Grand Prix");
    if (step == RACE && kmh < 1000) eng_ach_speed(kmh, top, WR_SET_N == 0 ? "speed_180" : "speed_250");
}
