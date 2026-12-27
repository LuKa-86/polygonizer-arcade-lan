/* pc_ach.h -- Prop Cycle's RECOMP ACHIEVEMENTS (docs/achievements-checklist.md; the list: packaging/achievements/propcycl.json). Work RAM, all named by
 * the game's own code: 0xE00CBC / 0xE00CC0 the state and its screen (3 / 3 = flying; the demo is another state), 0xE00E0C the course (3 = the final
 * stage), 0xE00E10 the story (ADVANCED), 0xE00E18 the stage's end (0 flying, 1 every point taken, 2 time up), 0xE00E4C the points, 0xE00E60 the
 * points required. Included by main.c only. */
#include "../engine/eng_ach_host.h"
#include "../engine/eng_achieve.h"
static void pc_achieve(void)
{
    static const char *const clear[4] = { "clear_cliff_rock", "clear_wind_woods", "clear_industarn", "clear_final" };
    static int was_fly, was_end = -1;
    const int fly = (int32_t)_W[0x0CBC] == 3 && (int32_t)_W[0x0CC0] == 3, end = (int32_t)_W[0x0E18], c = (int32_t)_W[0x0E0C] & 3;
    if (fly && !was_fly) { rl_ach_event("game_start"); rl_ach_presence(c == 3 ? "Flying the final stage" : "Flying"); }
    if (!fly && was_fly) rl_ach_presence("On the ground");
    if (fly && was_fly && was_end == 0 && (end == 1 || end == 2)) {
        const int story = (int16_t)W_A16(0xE10, 0), pts = (int32_t)_W[0x0E4C], need = (int32_t)_W[0x0E60];
        if (getenv("RL_ACH_TEST")) printf("[ACH] stage %d over: end %d story %d points %d required %d\n", c, end, story, pts, need);
        if (end == 1 && c != 3) rl_ach_event("perfect");
        if (c == 3 ? end == 1 : (story && pts >= need)) rl_ach_event(clear[c]);
    }
    was_fly = fly; was_end = end;
}
