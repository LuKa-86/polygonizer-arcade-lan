/* s21_ach.h -- Driver's Eyes' RECOMP ACHIEVEMENTS (docs/achievements-checklist.md; the list: packaging/achievements/driveyes.json). Found 2026-12-30 in scripted
 * runs: the game's step 0x101300 (8 the race, 9 the result, 0x1F out of time; 0 in the attract), the place - 1 at 0x900416, the speed 0x10005E (16.65 a km/h). */
#include "eng_ach_s21.h"
#define S21_ACH_ID "driveyes"
static void s21_achieve(void)
{
    const int step = (int)s21_m(0x101300, 2), kmh = (int)s21_m(0x10005E, 2) * 20 / 333;
    eng_ach_race(step == 8 ? ENG_ACH_RACING : step == 9 ? ENG_ACH_FINISHED : ENG_ACH_NONE, (int)s21_m(0x900416, 2) + 1, "Racing");
    if (step == 8 && kmh < 1000) { static int a, b; eng_ach_mark(&a, kmh, 200, "speed_200"); eng_ach_mark(&b, kmh, 300, "speed_300"); }
}
