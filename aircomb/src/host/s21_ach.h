/* s21_ach.h -- this game's RECOMP ACHIEVEMENTS (docs/achievements-checklist.md; the list: packaging/achievements/aircomb.json) */
#include "eng_ach_s21.h"
#define S21_ACH_ID "aircomb"
static void s21_achieve(void) { eng_hold(0, 0x9002CC, 2, 1, s21_m, s21_ach_poke); }   /* practice: the clock stands still */
