/* Ace Driver: Victory Lap (MAME `victlap`, World ADV2 Ver.B, 96/05/21) on the shared System 22 runtime (../raverace/src) -- the
 * same board as Ace Driver; what this game says about itself: which ROM chip is where, and what MAME's namcos22.cpp gives it.
 * The 68020 program is OUR translation (tools/import.sh: Ghidra + ../tools/gen/lift68k.py -> gen/rr_lifted_*.c); the master DSP and
 * the sound MCU are interpreted (src/vl_interp.c). */
#include "rr_game.h"
#include "rr_input.h"
#include "rr_lifted.h"

/* A player's first run: every chip taken out of MAME's zips by name and size (engine/romzip.c), the list as
 * ../acedriver/tools/setup_roms.py's GAMES["victlap"] plus the sound BIOS. */
static const char *const vl_zips[] = { "victlap.zip", "namcoc74.zip" };       /* (the DSP BIOS, c71.bin, is built into the engine) */
static const eng_rom_t vl_roms[] = {
    { "adv2_prgllb.4d", 0x80000, NULL, NULL },
    { "adv2_prglmb.2d", 0x80000, NULL, NULL },
    { "adv2_prgumb.8d", 0x80000, NULL, NULL },
    { "adv2_prguub.6d", 0x80000, NULL, NULL },
    { "adv1data.6r", 0x80000, NULL, NULL },
    { "adv1cg0.2a", 0x200000, NULL, NULL },
    { "adv1cg1.1c", 0x200000, NULL, NULL },
    { "adv1cg2.2d", 0x200000, NULL, NULL },
    { "adv1cg3.1e", 0x200000, NULL, NULL },
    { "adv1cg4.2f", 0x200000, NULL, NULL },
    { "adv1cg5.1j", 0x200000, NULL, NULL },
    { "adv1cg6.2k", 0x200000, NULL, NULL },
    { "adv1cg7.1n", 0x200000, NULL, NULL },
    { "adv1ccrl.5a", 0x200000, NULL, NULL },
    { "adv1ccrh.5c", 0x80000, NULL, NULL },
    { "adv1pot.l0", 0x80000, NULL, NULL },
    { "adv1pot.l1", 0x80000, NULL, NULL },
    { "adv1pot.l2", 0x80000, NULL, NULL },
    { "adv1pot.m0", 0x80000, NULL, NULL },
    { "adv1pot.m1", 0x80000, NULL, NULL },
    { "adv1pot.m2", 0x80000, NULL, NULL },
    { "adv1pot.u0", 0x80000, NULL, NULL },
    { "adv1pot.u1", 0x80000, NULL, NULL },
    { "adv1pot.u2", 0x80000, NULL, NULL },
    { "adv1wav0.10r", 0x100000, NULL, NULL },
    { "adv1wav1.10p", 0x100000, NULL, NULL },
    { "adv1wav2.10n", 0x100000, NULL, NULL },
    { "adv1wav3.10l", 0x100000, NULL, NULL },
    { "rr1gam.2d", 0x100, NULL, NULL },
    { "rr1gam.3d", 0x100, NULL, NULL },
    { "rr1gam.4d", 0x100, NULL, NULL },
    { "c74.bin", 0x4000, NULL, NULL },        /* the sound MCU BIOS: namcoc74.zip */
};

/* what the game writes on a blank EEPROM's first start (measured 2026-11-16: a window run from no vl_eeprom.nv), for the link to put
 * the cabinet number in before the game boots -- the same scheme as Ace Driver: block 0x000 valid, settings block 0x100 (magic 0x0156),
 * 8-bit ~sum of bytes 0..30 in byte 31 */
static const struct rr_ee_init vl_ee_init[2] = {
    { 0x000, { [31] = 0xFF } },
    { 0x100, { 0x01, 0x56, 0x10, 0x00, 0x03, 0xE0, 0x0B, 0xC0, 0x28, 0x28, 0x20, 0x22, 0x00, 0x13, 0x13, 0x13,
               0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x08 } },
};

/* RECOMP ACHIEVEMENTS (../raverace/include/rr_achieve.h). Work RAM, the same places as Ace Driver's, found 2026-12-22 by scripted races:
 *   0x10001D24  1 on the select screens, 0 in the race and the demo (which races laps by itself)     0x10001C00  the countdown, frames
 *   0x10001954  the race's time, frames     0x10001941  laps completed (-1 on the grid)     0x10003715  the position, 1 = first
 *   0x10001901  the class     0x10001907  the course     0x10001842  the speed, km/h */
#include "rr_achieve.h"
#include "../../engine/eng_practice.h"
/* THE GHOST CAR (engine/eng_ghost.h). Found 2026-12-27 with frame-by-frame memory against the display list: 0x10004014 / 1C / 18 the car's x, y, z,
 * 0x1000B02E its heading, 0x10000250 / 270 / 290 the camera's (the display list has z the other way round). Ace Driver keeps them in the same places. The models: the player's own car's */
#include "../../engine/eng_ghost.h"
static const eng_ghost_part vl_parts[] = {
    { 631, EG_FLAT, 0, 0, -262, 0 }, { 618, EG_BODY, 0, 0, 0, 0 }, { 619, EG_BODY, 0, 0, 0, 0 }, { 546, EG_BODY, 150, 1359, 110, 0 }, { 547, EG_BODY, 150, 1359, -90, -6 },
    { 548, EG_BODY, 150, 1359, 160, -23 }, { 572, EG_REAR, 716, 1359, 12, 0 }, { 543, EG_BODY, -150, 1359, 110, 0 }, { 544, EG_BODY, -150, 1359, -90, 6 }, { 545, EG_BODY, -150, 1359, 160, 23 },
    { 569, EG_REAR, -716, 1359, 12, 0 }, { 552, EG_BODY, 200, -1441, 200, 0 }, { 553, EG_BODY, 200, -1441, -80, -8 }, { 554, EG_BODY, 200, -1441, 200, -35 }, { 578, EG_REAR, 655, -1441, 75, 0 },
    { 549, EG_BODY, -200, -1441, 200, 0 }, { 550, EG_BODY, -200, -1441, -80, 8 }, { 551, EG_BODY, -200, -1441, 200, 35 }, { 575, EG_REAR, -655, -1441, 75, 0 } };
static const eng_ghost_car vl_car = { vl_parts, 19, 0, 3000, 900, 270 };
static void vl_achieve(void)
{
    static const char *const course[3] = { "High Speed", "Semi-Technical", "Technical" }, *const win_c[3] = { "win_highspeed", "win_semitech", "win_technical" };
    static const char *const win_k[3] = { "win_beginner", "win_expert", "win_pro" };
    const uint32_t c = rr_read(0x10001907, 1), k = rr_read(0x10001901, 1);
    const rr_ach_race_t r = { .select = rr_read(0x10001D24, 2) == 1, .clock = rr_read(0x10001C00, 2), .elapsed = rr_read(0x10001954, 2), .lap = (int8_t)rr_read(0x10001941, 1) };
    const int ev = rr_ach_race(&r);
    if (ev & RR_ACH_START) { char l[64]; snprintf(l, sizeof l, "Racing on the %s course", course[c < 3 ? c : 0]); rl_ach_event("race_start"); rl_ach_presence(l); }
    if (ev & RR_ACH_FINISH) {
        rl_ach_event("finish");
        if (rr_read(0x10003715, 1) == 1) { rl_ach_event("win"); if (c < 3) rl_ach_event(win_c[c]); if (k < 3) rl_ach_event(win_k[k]); }
    }
    if (ev & RR_ACH_RACING) eng_hold(0, 0x10001C00, 2, 1, rr_read, rr_write);   /* practice: the clock stands still. In the race only: the same count runs the start lights */
    eng_leader(ev & RR_ACH_RACING, (int)rr_read(0x10003715, 1));
    const eng_ghost_pose p = { (int32_t)rr_read(0x10004014, 4), (int32_t)rr_read(0x1000401C, 4), -(int32_t)rr_read(0x10004018, 4), (uint16_t)rr_read(0x1000B02E, 2), 0 };
    const int32_t cam[3] = { (int32_t)rr_read(0x10000250, 4), (int32_t)rr_read(0x10000270, 4), -(int32_t)rr_read(0x10000290, 4) };
    eng_ghost_frame(&vl_car, ev & (RR_ACH_START | RR_ACH_RACING), ev & RR_ACH_FINISH, (int)(c * 3 + k), r.lap, p, cam);
    eng_crash_signals(ev & RR_ACH_RACING, (int16_t)rr_read(0x10001842, 2), (int16_t)rr_read(0x10002470, 2), (int16_t)rr_read(0x10002E20, 2), false);     /* (no jumps) */
    if (r.select) rl_ach_presence("Choosing a course");
    else if (ev & RR_ACH_OVER) rl_ach_presence("Between races");
    if (ev & RR_ACH_RACING) rr_ach_speed((int16_t)rr_read(0x10001842, 2), 250, "speed_250");
}

static const rr_game_t vl = {
    .test_nav = { RR_SHIFT_DOWN, RR_SHIFT_UP, RR_GAS },
    .name = "victlap", .title = "Ace Driver: Victory Lap", .cfg_file = "vl_controls.cfg", .nv_file = "vl_eeprom.nv", .entry = L_47C,
    .prg = { "adv2_prguub.6d", "adv2_prgumb.8d", "adv2_prglmb.2d", "adv2_prgllb.4d" },      /* ROM_LOAD32_BYTE offsets 0, 1, 2, 3 */
    .cg = { "adv1cg0.2a", "adv1cg1.1c", "adv1cg2.2d", "adv1cg3.1e", "adv1cg4.2f", "adv1cg5.1j", "adv1cg6.2k", "adv1cg7.1n" },
    .ccrl = "adv1ccrl.5a", .ccrh = "adv1ccrh.5c", .tex_fixup = 0,           /* all 16 MB of texture: no Ace Driver fix-up */
    .pot = { { "adv1pot.l0", "adv1pot.l1", "adv1pot.l2" }, { "adv1pot.m0", "adv1pot.m1", "adv1pot.m2" },
             { "adv1pot.u0", "adv1pot.u1", "adv1pot.u2" } },
    .pot_chips = 3,
    .snd_data = "adv1data.6r",
    .wav = { { "adv1wav0.10r", 0x000000 }, { "adv1wav2.10n", 0x100000 }, { "adv1wav1.10p", 0x200000 }, { "adv1wav3.10l", 0x300000 } },
    .gamma = { "rr1gam.2d", "rr1gam.3d", "rr1gam.4d" },
    .eeprom = NULL,                                   /* no default image in the set: the game initialises a blank EEPROM */
    .keycus_off = 2, .keycus_val = 0x0188,            /* namcos22_keycus_r: NAMCOS22_VICTORY_LAP, offset 2 */
    .steer_add = 2048, .gas_add = 992, .brake_add = 3008,   /* handle_driving_io: Ace Driver / Victory Lap */
    .inputs_idle = 0xFFFF,                            /* INPUT_PORTS_START(victlap) = acedrive's */
    .steer_min = 0x200, .steer_max = 0xE00,           /* ADC.0 PORT_MINMAX(0x200, 0xe00) */
    .gas_max = 0x480, .brake_max = 0x240,             /* ADC.1 (0, 0x480), ADC.2 (0, 0x240) */
    .gas_delta = 120, .brake_delta = 80,              /* PORT_KEYDELTA(120) / (80) */
    .spin_pc = 0, .spin_op = 0,
    .zips = vl_zips, .nzips = 2, .roms = vl_roms, .nroms = (int)(sizeof vl_roms / sizeof vl_roms[0]),
    .log_file = "victlap.log",
    /* LINK PLAY (our fork): the cabinet number is A6-0x73FC = 0x10000C04 as in Ace Driver (0x2C64C copies it from the settings'
     * 0x1000C14A), but packed: the settings parse (0x2C3E0, from the EEPROM block 0x100 copy at A6+0x4030) takes byte 0x0C bits 7..5 */
    .link_cab_addr = 0x10000C04, .link_ee_block = { 0x100, -1 }, .link_ee_byte = 0x0C, .link_ee_shift = 5, .link_ee_sum8 = 1,
    .link_ee_init = vl_ee_init, .nlink_ee_init = 2,
    .link_max_cabinets = 4,                           /* the game numbers 8, but 8 linked windows were all over the place in the user's test (2026-11-16): 4 for now */
    .ram_code_at = 0x10010000, .ram_code_rom = 0x50000, .ram_code_size = 0x8000,   /* its program 0x50000.. copied to work RAM and run there (measured: 0x10010000..0x10017DF0 = ROM) */
    .ghost = true, .ach_id = "victlap", .achieve = vl_achieve,
};
const rr_game_t *g_rr_game = &vl;

/* gen/ is built with LIFT_LAST_PC: the instruction last started, so a crash message can say where the program was */
uint8_t g_lift_cov[0x100000];                /* one byte per even address of the 2 MB program: this instruction has run */
uint32_t g_lift_pc;
static void __attribute__((constructor)) lift_pc_src(void) { extern uint32_t *rr_pc_src; rr_pc_src = &g_lift_pc; }   /* save states read the running instruction here (gen/: LIFT_LAST_PC) */
extern const uint32_t *g_rr_last_pc;
__attribute__((constructor)) static void vl_last_pc(void) { g_rr_last_pc = &g_lift_pc; }
/* TEXTURE PAGES 8192 (not the engine's 4096): all of Victory Lap's 16 MB of texture then fits one page, so a run of quads is never
 * split by a page change (a race: 274588 page breaks -> 0 over 2600 frames; draw 4.7 -> 3.9 ms a frame in a window on Iris Xe, and
 * the start line of a 4-window linked test mostly back under 16.7 ms). Pictures identical but for ~10 texel-edge pixels.
 * ENG_ATLAS_DIM set by the user still wins. */
#include <stdlib.h>
__attribute__((constructor)) static void vl_atlas(void) { if (!getenv("ENG_ATLAS_DIM")) setenv("ENG_ATLAS_DIM", "8192", 0); }
