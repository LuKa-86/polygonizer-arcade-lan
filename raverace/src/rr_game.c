/* Rave Racer's table: what this runtime did before it was made per-game (byte-identical by construction). */
#include "rr_game.h"
#include "rr_input.h"
#include "rr_lifted.h"

/* RECOMP ACHIEVEMENTS (../include/rr_achieve.h). Work RAM, found 2026-12-22 (a recorded drive replayed, its lap made the last one):
 *   0x1000A332  the state word: 0x12 .. 0x19 the transmission and course select, 0 the race     0x1000A343  the course: 0 Short, 1 City, 2 Long,
 *   3 Mountain, + 4 its Time Trial (one rival)     0x1000A32C  the countdown, frames     0x1000D208  the race's time, frames
 *   0x1000A04B  laps completed (-1 on the grid)     0x1000A04F  the position, 1 = first     0x1000A088  the speed, km/h */
#include "rr_achieve.h"
#include "../../engine/eng_practice.h"
/* THE GHOST CAR (engine/eng_ghost.h). Found 2026-12-27 from the display list and work RAM of the same frames: 0x1000A092 / 96 / 9A the car's x, y, z in the
 * list's own units, 0x1000A0A0 its heading, 0x10008042 / 46 / 4A the camera (the list shows it a frame later). The models: the second rival's car */
#include "../../engine/eng_ghost.h"
static const eng_ghost_part rv_parts[] = { { 1959, EG_FLAT, 0, 0 }, { 1950, EG_BODY, 0, 0 }, { 1960, EG_BODY, 0, 0 },
    { 2089, EG_FRONT, 812, 2887 }, { 2083, EG_FRONT, -812, 2887 }, { 2109, EG_REAR, 0, 0 } };
static const eng_ghost_car rv_car = { rv_parts, 6, 650, 4200, 1100, 350 };
static void rv_ghost(int ev, int course, int laps)
{
    const eng_ghost_pose at = { (int32_t)rr_read(0x1000A092, 4), (int32_t)rr_read(0x1000A096, 4), (int32_t)rr_read(0x1000A09A, 4), (uint16_t)rr_read(0x1000A0A0, 2), 0 };
    const int32_t cam[3] = { (int32_t)rr_read(0x10008042, 4), (int32_t)rr_read(0x10008046, 4), (int32_t)rr_read(0x1000804A, 4) };
    eng_ghost_frame(&rv_car, ev & (RR_ACH_START | RR_ACH_RACING), ev & RR_ACH_FINISH, course, laps, at, cam);
    eng_crash_frame(ev & RR_ACH_RACING, (int16_t)rr_read(0x1000A088, 2), at.y);
}
static void rv_achieve(void)
{
    eng_hold(0, 0x1000A32C, 2, 1, rr_read, rr_write);   /* practice: the clock stands still */
    static const char *const name[4] = { "Short", "City", "Long", "Mountain" }, *const win[4] = { "win_short", "win_city", "win_long", "win_mountain" };
    const uint32_t state = rr_read(0x1000A332, 2), course = rr_read(0x1000A343, 1) & 7;
    const rr_ach_race_t r = { .select = state >= 0x12 && state <= 0x19, .clock = rr_read(0x1000A32C, 2), .elapsed = rr_read(0x1000D208, 2), .lap = (int8_t)rr_read(0x1000A04B, 1) };
    const int ev = rr_ach_race(&r);
    rv_ghost(ev, (int)course, r.lap);
    if (ev & RR_ACH_START) { char l[64]; snprintf(l, sizeof l, "%s on %s", course & 4 ? "Time Trial" : "Racing", name[course & 3]); rl_ach_event("race_start"); rl_ach_presence(l); }
    if (ev & RR_ACH_FINISH) {
        rl_ach_event("finish");
        if (rr_read(0x1000A04F, 1) == 1) { if (course & 4) rl_ach_event("tt_win"); else { rl_ach_event("win"); rl_ach_event(win[course & 3]); } }
    }
    eng_leader(ev & RR_ACH_RACING, course & 4 ? 0 : (int)rr_read(0x1000A04F, 1));
    if (r.select) rl_ach_presence("Choosing a course");
    else if (ev & RR_ACH_OVER) rl_ach_presence("Between races");
    if (ev & RR_ACH_RACING) rr_ach_speed((int16_t)rr_read(0x1000A088, 2), 200, "speed_200");
}

static const rr_game_t rave = {
    .test_nav = { RR_STEER_LEFT, RR_STEER_RIGHT, RR_GAS, RR_BRAKE },
    .name = "raverace", .title = "Rave Racer", .log_file = "raveracer.log", .cfg_file = "rr_controls.cfg", .nv_file = "rr_eeprom.nv", .entry = L_4000, .autosetup = 1,
    .prg = { "rv2_prguub.6d", "rv2_prgumb.8d", "rv2_prglmb.2d", "rv2_prgllb.4d" },
    .cg = { "rv1cg0.1a", "rv1cg1.1c", "rv1cg2.1d", "rv1cg3.1e", "rv1cg4.1f", "rv1cg5.1j", "rv1cg6.1k", "rv1cg7.1n" },
    .ccrl = "rv1ccrl.5a", .ccrh = "rv1ccrh.5c",
    .pot = { { "rv1potl0.5b", "rv1potl1.4b", "rv1potl2.3b", "rv1potl3.2b" },
             { "rv1potm0.5c", "rv1potm1.4c", "rv1potm2.3c", "rv1potm3.2c" },
             { "rv1potu0.5d", "rv1potu1.4d", "rv1potu2.3d", "rv1potu3.2d" } },
    .pot_chips = 4,
    .join_corners = 2,
    .snd_data = "rv1data.6r",
    .wav = { { "rv1wav0.10r", 0x000000 }, { "rv1wav2.10n", 0x100000 }, { "rv1wav1.10p", 0x200000 }, { "rv1wav3.10l", 0x300000 } },
    .gamma = { "rr1gam.2d", "rr1gam.3d", "rr1gam.4d" },
    .eeprom = "rv1eeprm.9e",
    .keycus_off = -1,
    .steer_add = 32, .gas_add = 992, .brake_add = 3008,
    .inputs_idle = 0xFEFF, .steer_min = 0x280, .steer_max = 0xD80, .gas_max = 0x610, .brake_max = 0x610, .gas_delta = 160, .brake_delta = 160,
    .spin_pc = 0x452D, .spin_op = 0x2000,
    .select_addr = 0x1000A332, .select_vals = { 0x12, 0x17 },   /* the game's state word: 0x12 SELECT YOUR TRANSMISSION, 0x17 SELECT A COURSE (0x18/0x19/0 the race) */
    .ghost = true, .ach_id = "raverace", .achieve = rv_achieve,
};
const rr_game_t *g_rr_game = &rave;
