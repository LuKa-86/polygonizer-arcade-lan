/* Ridge Racer (MAME `ridgerac`, World RR2 Ver.B, 1994-01-17) on the shared System 22 runtime (../raverace/src) -- the same board as
 * Ridge Racer 2; what this game says about itself: which ROM chip is where, and what MAME's namcos22.cpp gives it (init_ridgerac:
 * NAMCOS22_RIDGE_RACER). The 68020 program is OUR translation (tools/import.sh: Ghidra + ../tools/gen/lift68k.py -> gen/rr_lifted_*.c);
 * the master DSP and the sound MCU are interpreted (../victlap/src/vl_interp.c). */
#include "rr_game.h"
#include "rr_lifted.h"
#include "rr_mem.h"
#include "rr_hw.h"
/* FORCE FEEDBACK (a force-feedback wheel; a game pad's rumble -- engine/eng_ffb.c). Ridge Racer's cabinet has no wheel motor, so the force
 * is made from the game's state, as Ridge Racer 2's (ridgera2/src/r2_game.c r2_ffb): a pull back to the middle growing with the speed,
 * and a shake when the speed falls faster than the brakes can take it (a wall, a car). This program keeps the speed at 0x10009000
 * (km/h as the speedometer shows it: found 2026-12-17 from RAM snapshots of an accelerating race, 78 at the dial's 78); its race
 * display is polygons, not the text layer RR2's check reads, so "racing" is the car moving (0 on every menu). */
static double rg_ffb(void)
{
    extern uint32_t rr_frame;
    static uint32_t last = ~0u; static int prev_speed, shake_left; static double shake_amp;
    int speed = (int16_t)rr_read(0x10009000, 2);
    if (speed < 0) speed = 0;
    if (rr_frame != last) {
        last = rr_frame;
        const int loss = prev_speed - speed;
        if (speed > 0 && loss >= 6) { shake_left = 12; shake_amp = loss >= 40 ? 0.9 : 0.3 + 0.6 * (loss - 6) / 34.0; }
        else if (shake_left > 0) shake_left--;
        prev_speed = speed;
    }
    if (speed <= 0 && shake_left <= 0) return 0.0;
    const double off = ((int)g_hw.steer - 0x800) / (double)(0xD80 - 0x800);          /* -1..1, + = the higher A-D side */
    double f = (0.15 + 0.55 * (speed > 150 ? 1.0 : speed / 150.0)) * off;
    if (shake_left > 0) f += ((shake_left >> 1) & 1 ? shake_amp : -shake_amp) * shake_left / 12.0;
    return f > 1 ? 1 : f < -1 ? -1 : f;
}

/* A player's first run: every chip taken out of MAME's zips by name and size (engine/romzip.c), the list as
 * ../acedriver/tools/setup_roms.py's GAMES["ridgerac"] plus the sound BIOS. */
static const char *const rg_zips[] = { "ridgerac.zip", "namcoc74.zip" };      /* (the DSP BIOS, c71.bin, is built into the engine) */
static const eng_rom_t rg_roms[] = {
    { "rr2_prgllb.4d", 0x80000, NULL, NULL },
    { "rr2_prglmb.2d", 0x80000, NULL, NULL },
    { "rr2_prgumb.8d", 0x80000, NULL, NULL },
    { "rr2_prguub.6d", 0x80000, NULL, NULL },
    { "rr1data.6r", 0x80000, NULL, NULL },
    { "rr1cg0.bin", 0x200000, NULL, NULL },
    { "rr1cg1.bin", 0x200000, NULL, NULL },
    { "rr1cg2.bin", 0x200000, NULL, NULL },
    { "rr1cg3.bin", 0x200000, NULL, NULL },
    { "rr1ccrl.bin", 0x200000, NULL, NULL },
    { "rr1ccrh.bin", 0x80000, NULL, NULL },
    { "rr1potl0.5b", 0x80000, NULL, NULL },
    { "rr1potl1.4b", 0x80000, NULL, NULL },
    { "rr1potm0.5c", 0x80000, NULL, NULL },
    { "rr1potm1.4c", 0x80000, NULL, NULL },
    { "rr1potu0.5d", 0x80000, NULL, NULL },
    { "rr1potu1.4d", 0x80000, NULL, NULL },
    { "rr1wav0.10r", 0x100000, NULL, NULL },
    { "rr1wav1.10p", 0x100000, NULL, NULL },
    { "rr1wav2.10n", 0x100000, NULL, NULL },
    { "rr1wav3.10l", 0x100000, NULL, NULL },
    { "rr1gam.2d", 0x100, NULL, NULL },
    { "rr1gam.3d", 0x100, NULL, NULL },
    { "rr1gam.4d", 0x100, NULL, NULL },
    { "c74.bin", 0x4000, NULL, NULL },        /* the sound MCU BIOS: namcoc74.zip */
};

/* RECOMP ACHIEVEMENTS (RecompLauncher; ../raverace/src/rr_main.c calls this once each frame when the launcher is listening). The game's
 * RAM, found 2026-12-21/22 from snapshots of scripted races (a coin, the wheel held on a course, the accelerator held; RR_POKE froze the
 * clock and held the car's own speed 0x10008060 high -- the speedometer is it times 0x100098CE's scale, code at 0x708E -- so it won):
 *   0x10000807  the game's screen: 1 the demo, 2 a coin in / choosing, 3 playing (the race, its result, its game over)
 *   0x100008F5  the course: 0 Novice, 1 Intermediate, 2 Advanced, 3 T.T. (the wheel's place on the select screen)
 *   0x100099A3  the race position, 1 = first (13 = last), kept through the result screen
 *   0x100099A8  checkpoints passed in this race          0x100099A9  the countdown's seconds (BCD)
 *   0x100099DA  the lap times, 4 bytes each (BCD m ss mmm, as the records): lap 1, 2, 3 -- they stop counting at the finish (and at time-up,
 *               when the countdown shows 00)
 *   0x10009000  the speed, km/h (rg_ffb above)
 * The factory records (ROM 0x125E0: move.l #<BCD>,(0x1A1E + 4 * course, A6) laps, (0x1A2E + 4 * course, A6) totals): Novice 2'43"765,
 * Intermediate 3'26"765, Advanced 4'47"765, T.T. 4'26"765. The Time Trial achievement is beating the ROM's 4'26"765, not the record the
 * machine holds now (the EEPROM's, which players lower).
 * Each event fires once a race; the list (packaging/achievements/ridgerac.json) maps them to achievements. */
#include <stdio.h>
#include "rl_achievements.h"
static uint32_t rg_bcd_ms(uint32_t b)                 /* 0x04267650 (4'26"765) -> 266765 */
{
    const int d[8] = { b >> 28 & 15, b >> 24 & 15, b >> 20 & 15, b >> 16 & 15, b >> 12 & 15, b >> 8 & 15, b >> 4 & 15, b & 15 };
    return (uint32_t)(((d[0] * 10 + d[1]) * 60 + d[2] * 10 + d[3]) * 1000 + d[4] * 100 + d[5] * 10 + d[6]);
}
static void rg_achieve(void)
{
    static const char *const course_name[4] = { "Novice", "Intermediate", "Advanced", "T.T." };
    static const char *const win_event[3] = { "win_novice", "win_intermediate", "win_advanced" };
    static uint8_t was_screen, was_cp; static int was_speed;
    static uint32_t was_total; static int still; static bool done;   /* this race: the lap clocks' sum, frames it has not moved, finished */
    const uint8_t screen = (uint8_t)rr_read(0x10000807, 1), cp = (uint8_t)rr_read(0x100099A8, 1), course = (uint8_t)rr_read(0x100008F5, 1) & 3;
    const int speed = (int16_t)rr_read(0x10009000, 2);
    uint32_t total = 0;
    for (int k = 0; k < 3; k++) total += rg_bcd_ms(rr_read(0x100099DA + 4u * (uint32_t)k, 4));
    if (screen != was_screen) {
        char line[64];
        if (screen == 3) { rl_ach_event("race_start"); snprintf(line, sizeof line, "Racing on %s", course_name[course]); }
        else snprintf(line, sizeof line, "%s", screen == 2 ? "Choosing a course" : "Watching the demo");
        rl_ach_presence(line);
        done = false; still = 0;
    }
    else if (screen == 3) {                           /* only within one race: the jump to a new screen is not a checkpoint or a finish */
        if (cp > was_cp) rl_ach_event("checkpoint");
        if (speed >= 150 && was_speed < 150) rl_ach_event("speed_150");
        if (speed >= 200 && was_speed < 200) rl_ach_event("speed_200");
        /* THE FINISH: the lap clocks have run and now stand still, with time on the countdown (at time-up it shows 00). The position at
         * that moment decides the win. ponytail: a finish in the last second, the countdown already at 00, is taken for a time-up. */
        still = total && total == was_total ? still + 1 : 0;
        if (!done && still == 20 && (rr_read(0x100099A9, 1) & 0xFF)) {
            done = true;
            rl_ach_event("finish");
            if (course == 3) { if (total < rg_bcd_ms(0x04267650)) rl_ach_event("tt_beat_record"); }   /* T.T.: the ROM's record */
            else if (rr_read(0x100099A3, 1) == 1) { rl_ach_event("win"); rl_ach_event(win_event[course]); }
        }
    }
    was_screen = screen; was_cp = cp; was_speed = speed; was_total = total;
}

static const rr_game_t rg = {
    .name = "ridgerac", .title = "Ridge Racer", .cfg_file = "rg_controls.cfg", .nv_file = "rg_eeprom.nv", .entry = L_9C74,
    .prg = { "rr2_prguub.6d", "rr2_prgumb.8d", "rr2_prglmb.2d", "rr2_prgllb.4d" },  /* ROM_LOAD32_BYTE offsets 0, 1, 2, 3 */
    .cg = { NULL, NULL, NULL, NULL, "rr1cg0.bin", "rr1cg1.bin", "rr1cg2.bin", "rr1cg3.bin" },   /* the upper 8 MB, as Ridge Racer 2 */
    .ccrl = "rr1ccrl.bin", .ccrh = "rr1ccrh.bin", .tex_fixup = 1,           /* MAME init_tables: Ridge Racer 1/2 */
    .pot = { { "rr1potl0.5b", "rr1potl1.4b" }, { "rr1potm0.5c", "rr1potm1.4c" }, { "rr1potu0.5d", "rr1potu1.4d" } },
    .pot_chips = 2,
    .snd_data = "rr1data.6r",
    .wav = { { "rr1wav0.10r", 0x000000 }, { "rr1wav2.10n", 0x100000 }, { "rr1wav1.10p", 0x200000 }, { "rr1wav3.10l", 0x300000 } },
    .gamma = { "rr1gam.2d", "rr1gam.3d", "rr1gam.4d" },
    .eeprom = NULL,                                   /* no default image in the set: the game initialises a blank EEPROM */
    .keycus_off = -1,                                 /* namcos22_keycus_r: no case for NAMCOS22_RIDGE_RACER */
    .no_link = 1,                                     /* the first Ridge Racer has no link play (Ridge Racer 2 brought it) */
    .steer_add = 0x160, .gas_add = 884, .brake_add = 809,   /* handle_driving_io: Ridge Racer 1/2 */
    .inputs_idle = 0xFEFF,                            /* INPUT_PORTS_START(ridgera): cabinet 0x0100 = 0 Standard, the rest active-low 1 */
    .steer_min = 0x280, .steer_max = 0xD80,           /* ADC.0 PORT_MINMAX(0x280, 0xd80) */
    .gas_max = 0x610, .brake_max = 0x610,             /* ADC.1 / ADC.2 (0, 0x610) */
    .gas_delta = 160, .brake_delta = 160,             /* PORT_KEYDELTA(160) */
    .spin_pc = 0, .spin_op = 0,
    .zips = rg_zips, .nzips = 2, .roms = rg_roms, .nroms = (int)(sizeof rg_roms / sizeof rg_roms[0]),
    .log_file = "ridgeracer.log",
    .ffb_synth = rg_ffb,                              /* a force-feedback wheel / pad rumble, from the game's speed (above) */
    .ach_id = "ridgerac", .achieve = rg_achieve,      /* Recomp Achievements (above) */
};
const rr_game_t *g_rr_game = &rg;

/* gen/ is built with LIFT_LAST_PC: the instruction last started, so a crash message can say where the program was */
uint8_t g_lift_cov[0x100000];                /* one byte per even address of the 2 MB program: this instruction has run */
uint32_t g_lift_pc;
static void __attribute__((constructor)) lift_pc_src(void) { extern uint32_t *rr_pc_src; rr_pc_src = &g_lift_pc; }   /* save states read the running instruction here (gen/: LIFT_LAST_PC) */
extern const uint32_t *g_rr_last_pc;
__attribute__((constructor)) static void rg_last_pc(void) { g_rr_last_pc = &g_lift_pc; }
