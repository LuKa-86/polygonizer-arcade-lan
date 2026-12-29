#ifndef RR_ACHIEVE_H
#define RR_ACHIEVE_H
/* RECOMP ACHIEVEMENTS (RecompLauncher), what the racing games share: a race from the select screens to the finish, seen in the game's RAM.
 * A game's rr_game_t.achieve fills rr_ach_race_t each emulated frame and fires its own events from what rr_ach_race answers; the events'
 * achievements are in packaging/achievements/<id>.json, how each address was found in docs/achievements-checklist.md. */
#include <stdio.h>
#include "rr_mem.h"
#include "../../engine/eng_lamps.h"
#include "rl_achievements.h"

typedef struct {
    bool     select;      /* on the select screens: a player is there (a demo that races laps by itself never passes them) */
    uint32_t clock;       /* the countdown, 0 = time up */
    uint32_t elapsed;     /* the race's own time, in any unit: it runs through the race and stands still from the finish (or the time-up) on */
    int      lap;         /* laps completed; negative before the first crossing of the line */
} rr_ach_race_t;
#include "../../engine/eng_ffb.h"     /* eng_crash_frame */
enum { RR_ACH_START = 1, RR_ACH_FINISH = 2, RR_ACH_OVER = 4, RR_ACH_RACING = 8 };   /* OVER: with the finish, or a time-up; RACING: every frame between */

static inline int rr_ach_race(const rr_ach_race_t *r)
{
    static bool armed, racing; static uint32_t was; static int still, laps, since_lap, was_lap;
    int ev = 0;
    if (r->select) { armed = true; racing = false; }
    else if (armed && r->clock && r->elapsed != was) { armed = false; racing = true; laps = still = 0; since_lap = 1000; ev = RR_ACH_START; }
    else if (racing) {
        since_lap++;
        if (r->lap > was_lap && r->lap > 0) { laps++; since_lap = 0; }
        still = r->elapsed == was ? still + 1 : 0;
        /* THE FINISH: the time stops just as a lap is completed, with time left on the countdown (a time-up stops it at 0, anywhere) */
        if (still == 20 && laps && since_lap < 60 && r->clock) { racing = false; ev = RR_ACH_FINISH | RR_ACH_OVER; }
        else if (still == 120 && !r->clock) { racing = false; ev = RR_ACH_OVER; }
    }
    was = r->elapsed; was_lap = r->lap;
    return ev | (racing ? RR_ACH_RACING : 0);
}
/* once, when the speed passes a mark */
static inline void rr_ach_speed(int kmh, int mark, const char *event)
{
    static int was; if (kmh >= mark && was < mark) rl_ach_event(event); was = kmh;
}

/* RIDGE RACER AND RIDGE RACER 2: the same routines at other addresses. The lap times are BCD m ss mmm like the records (Ridge Racer's code at
 * 0x120A0 / 0x121A2, Ridge Racer 2's at 0x18A96 / 0x18C22); both ROMs carry the same factory records (0x125E0, 0x19226). */
typedef struct { uint32_t course, position, checkpoints, countdown, laps, speed, go; } rr_ach_ridge_t;   /* bytes; laps: 3 x 4 bytes; speed: a word; go: the word 0x10000808 from the start signal on */
static inline uint32_t rr_ach_bcd_ms(uint32_t b)      /* 0x04267650 (4'26"765) -> 266765 */
{
    uint32_t d[7]; for (int i = 0; i < 7; i++) d[i] = b >> (28 - 4 * i) & 15;
    return ((d[0] * 10 + d[1]) * 60 + d[2] * 10 + d[3]) * 1000 + d[4] * 100 + d[5] * 10 + d[6];
}
/* returns RR_ACH_* bits as rr_ach_race does (RACING from the start signal: the lap times only run from the line on), and the laps begun (*laps) */
static inline int rr_ach_ridge(const rr_ach_ridge_t *a, int *laps)
{
    static const char *const course_name[4] = { "Novice", "Intermediate", "Advanced", "T.T." };
    static const char *const win_event[3] = { "win_novice", "win_intermediate", "win_advanced" };
    static uint8_t was_screen, was_cp; static int was_speed, still; static uint32_t was_total; static bool done;
    const uint8_t screen = (uint8_t)rr_read(0x10000807, 1), cp = (uint8_t)rr_read(a->checkpoints, 1), course = (uint8_t)rr_read(a->course, 1) & 3;   /* 1 the demo, 2 choosing, 3 playing */
    const int speed = (int16_t)rr_read(a->speed, 2);
    static bool running; int ev = 0; *laps = 0;
    uint32_t total = 0; for (uint32_t k = 0; k < 3; k++) { const uint32_t t = rr_ach_bcd_ms(rr_read(a->laps + 4 * k, 4)); total += t; *laps += t != 0; }
    eng_leader(screen == 3 && !done && course < 3, (int)rr_read(a->position, 1));
    if (screen != was_screen) {
        char line[64];
        if (screen == 3) { rl_ach_event("race_start"); snprintf(line, sizeof line, "Racing on %s", course_name[course]); }
        else snprintf(line, sizeof line, "%s", screen == 2 ? "Choosing a course" : "Watching the demo");
        rl_ach_presence(line); done = running = false; still = 0;
    }
    else if (screen == 3) {                           /* only within one race: the jump to a new screen is not a checkpoint or a finish */
        if (cp > was_cp) rl_ach_event("checkpoint");
        if (speed >= 150 && was_speed < 150) rl_ach_event("speed_150");
        if (speed >= 200 && was_speed < 200) rl_ach_event("speed_200");
        /* THE FINISH: the lap times have run and now stand still, with time on the countdown (at time-up it shows 00). ponytail: a finish in
         * the last second, the countdown already at 00, is taken for a time-up. */
        still = total && total == was_total ? still + 1 : 0;
        if (!running && !done && rr_read(0x10000808, 2) == a->go) { running = true; ev |= RR_ACH_START; }
        if (!done && still == 20 && (rr_read(a->countdown, 1) & 0xFF)) {
            done = true; ev = RR_ACH_FINISH | RR_ACH_OVER; rl_ach_event("finish");
            if (course == 3) { if (total < rr_ach_bcd_ms(0x04267650)) rl_ach_event("tt_beat_record"); }   /* T.T.: the ROM's record, not the machine's */
            else if (rr_read(a->position, 1) == 1) { rl_ach_event("win"); rl_ach_event(win_event[course]); }
        }
    }
    was_screen = screen; was_cp = cp; was_speed = speed; was_total = total;
    return ev | (running && !done ? RR_ACH_RACING : 0);
}
#endif
