/* Ace Driver: Racing Evolution (MAME `acedrive`, World AD2) on the shared System 22 runtime (../raverace/src) -- the ONLY thing this
 * game says about itself: which ROM chip is where, and the handful of board behaviours MAME's namcos22.cpp gives it. */
#include "rr_game.h"
#include "rr_input.h"
#include "rr_lifted.h"

/* Developer screens left in the program: nothing reaches them (no absolute, PC-relative or table reference in the ROM); found
 * 2026-10-06 by their strings, run in MAME first (tools/mame/jump_to.lua with the Test switch held) and seeded into Ghidra
 * (ghidra/seeds/debug.calls). Each loops while the Test switch is on and leaves through 0x97E8 when it goes off. */
static const rr_debug_t ace_debug[] = {
    { "Object viewer",              0x5EFC, "A 3D model by CODE: position POSIX/Y/Z, rotation THX/Y/Z, polygon POLY." },
    { "Object viewer (sky)",        0x5F64, "The same over the sky backdrop, with the model's FLAG word." },
    { "Object viewer (offsets)",    0x5FEC, "A model with X/Z, offset OX/OY/OZ and rotation THX/THY." },
    { "Sprite viewer",              0x6070, "A sprite by BN: position, SIZE, colour mode CMODE, CZ, palette." },
    { "Character viewer",           0x60CE, "Every text-layer character: BASE / OFFSET / ATR over a hex grid." },
    { "Results screen test",        0x610C, "The race results / ranking screen on its own." },
};

/* A player's first run: every chip taken out of MAME's zips by name, size and CRC (engine/romzip.c), the list as
 * tools/setup_roms.py's (GAMES["acedrive"]) plus the sound BIOS. */
static const char *const ace_zips[] = { "acedrive.zip", "namcoc74.zip" };      /* (the DSP BIOS, c71.bin, is built into the engine) */
static const eng_rom_t ace_roms[] = {
    { "ad2_prgll.4d", 0x80000, NULL, NULL },
    { "ad2_prglm.2d", 0x80000, NULL, NULL },
    { "ad2_prgum.8d", 0x80000, NULL, NULL },
    { "ad2_prguu.6d", 0x80000, NULL, NULL },
    { "ad1data.6r", 0x80000, NULL, NULL },
    { "ad1cg0.1a", 0x200000, NULL, NULL },
    { "ad1cg1.2a", 0x200000, NULL, NULL },
    { "ad1cg2.3a", 0x200000, NULL, NULL },
    { "ad1cg3.5a", 0x200000, NULL, NULL },
    { "ad1ccrl.1c", 0x200000, NULL, NULL },
    { "ad1ccrh.2c", 0x80000, NULL, NULL },
    { "ad1potl0.5b", 0x80000, NULL, NULL },
    { "ad1potl1.4b", 0x80000, NULL, NULL },
    { "ad1potm0.5c", 0x80000, NULL, NULL },
    { "ad1potm1.4c", 0x80000, NULL, NULL },
    { "ad1potu0.5d", 0x80000, NULL, NULL },
    { "ad1potu1.4d", 0x80000, NULL, NULL },
    { "ad1wave0.10r", 0x100000, NULL, NULL },
    { "ad1wave1.10p", 0x100000, NULL, NULL },
    { "ad1wave2.10n", 0x100000, NULL, NULL },
    { "ad1wave3.10l", 0x100000, NULL, NULL },
    { "rr1gam.2d", 0x100, NULL, NULL },
    { "rr1gam.3d", 0x100, NULL, NULL },
    { "rr1gam.4d", 0x100, NULL, NULL },
    { "c74.bin", 0x4000, NULL, NULL },        /* the sound MCU BIOS: namcoc74.zip */
};

int ads_supp_jump(uint32_t t, uint32_t at);   /* gen_supp/ads_lifted_tab.c (tools/supplement.sh) */
/* what the game writes on a blank EEPROM's first start, for the link to put the cabinet number in before the game boots (0x2C8C0: it
 * looks for a valid block in 0x000..0x0E0 -- none = it starts over -- then reads the settings block 0x100, magic 0x0141; 8-bit checksums) */
static const struct rr_ee_init ad_ee_init[2] = {
    { 0x000, { [31] = 0xFF } },
    { 0x100, { 0x01, 0x41, 0x10, 0x00, 0x03, 0xE0, 0x0B, 0xC0, 0x28, 0x28, 0x28, 0x28, 0x02, 0x01, 0x01, 0x00,
               0x00, 0x00, 0x00, 0x00, 0x5B, 0x5B, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x41 } },
};
/* WIDESCREEN HUD: the race HUD is up while the TIME label (text row 2, cols 2-5) or the LAP TIME label (row 2, cols 28-35) is on
 * screen. Measured over text dumps every 30 frames of a coined BEGINNER race (start line to GAME OVER, 191 frames) and 6000 frames of
 * attract (2026-10-28): on every race frame, the attract demo race included, and on no title, class select, ranking or "1 TO 1" screen. */
static const uint16_t ad_hud_marks[][3] = { { 2, 2, 0x10D4 }, { 2, 28, 0x10CC }, { 2, 32, 0x10D4 } };

/* RECOMP ACHIEVEMENTS (../raverace/include/rr_achieve.h). Work RAM, the same places as Victory Lap's, found 2026-12-22 by scripted races:
 *   0x10001D24  1 on the select screens, 0 in the race and the demo (which races laps by itself)     0x10001C00  the countdown, frames
 *   0x10001954  the race's time, frames     0x10001941  laps completed (-1 on the grid)     0x10003715  the position, 1 = first
 *   0x10001901  the class     0x10001842  the speed, km/h */
#include "rr_achieve.h"
#include "../../engine/eng_practice.h"
/* THE GHOST CAR (engine/eng_ghost.h). Found 2026-12-27 with frame-by-frame memory against the display list: 0x10004014 / 1C / 18 the car's x, y, z,
 * 0x1000B02E its heading, 0x10000250 / 270 / 290 the camera's (the display list has z the other way round). Victory Lap keeps them in the same places. The models: the player's own car's */
#include "../../engine/eng_ghost.h"
static const eng_ghost_part ad_parts[] = {
    { 524, EG_FLAT, 0, 0, -262, 0 }, { 590, EG_BODY, 0, 0, 0, 0 }, { 591, EG_BODY, 0, 0, 0, 0 }, { 539, EG_BODY, 150, 1359, 110, 0 }, { 540, EG_BODY, 150, 1359, -90, -6 },
    { 541, EG_BODY, 150, 1359, 160, -23 }, { 565, EG_REAR, 716, 1359, 12, 0 }, { 536, EG_BODY, -150, 1359, 110, 0 }, { 537, EG_BODY, -150, 1359, -90, 6 }, { 538, EG_BODY, -150, 1359, 160, 23 },
    { 562, EG_REAR, -716, 1359, 12, 0 }, { 545, EG_BODY, 200, -1441, 200, 0 }, { 546, EG_BODY, 200, -1441, -80, -8 }, { 547, EG_BODY, 200, -1441, 200, -35 }, { 571, EG_REAR, 655, -1441, 75, 0 },
    { 542, EG_BODY, -200, -1441, 200, 0 }, { 543, EG_BODY, -200, -1441, -80, 8 }, { 544, EG_BODY, -200, -1441, 200, 35 }, { 568, EG_REAR, -655, -1441, 75, 0 } };
static const eng_ghost_car ad_car = { ad_parts, 19, 0, 3000, 900, 270 };
static void ad_achieve(void)
{
    const int expert = rr_read(0x10001901, 1) == 1;
    const rr_ach_race_t r = { .select = rr_read(0x10001D24, 2) == 1, .clock = rr_read(0x10001C00, 2), .elapsed = rr_read(0x10001954, 2), .lap = (int8_t)rr_read(0x10001941, 1) };
    const int ev = rr_ach_race(&r);
    if (ev & RR_ACH_START) { rl_ach_event("race_start"); rl_ach_presence(expert ? "Racing in the Expert class" : "Racing in the Beginner class"); }
    if (ev & RR_ACH_FINISH) {
        rl_ach_event("finish");
        if (rr_read(0x10003715, 1) == 1) { rl_ach_event("win"); rl_ach_event(expert ? "win_expert" : "win_beginner"); }
    }
    if (ev & RR_ACH_RACING) eng_hold(0, 0x10001C00, 2, 1, rr_read, rr_write);   /* practice: the clock stands still. In the race only: the same count runs the start lights */
    eng_leader(ev & RR_ACH_RACING, (int)rr_read(0x10003715, 1));
    const eng_ghost_pose p = { (int32_t)rr_read(0x10004014, 4), (int32_t)rr_read(0x1000401C, 4), -(int32_t)rr_read(0x10004018, 4), (uint16_t)rr_read(0x1000B02E, 2), 0 };
    const int32_t cam[3] = { (int32_t)rr_read(0x10000250, 4), (int32_t)rr_read(0x10000270, 4), -(int32_t)rr_read(0x10000290, 4) };
    eng_ghost_frame(&ad_car, ev & (RR_ACH_START | RR_ACH_RACING), ev & RR_ACH_FINISH, expert, r.lap, p, cam);
    eng_crash_signals(ev & RR_ACH_RACING, (int16_t)rr_read(0x10001842, 2), (int16_t)rr_read(0x10002470, 2), (int16_t)rr_read(0x10002E20, 2), false);     /* (no jumps) */
    if (r.select) rl_ach_presence("Choosing a class");
    else if (ev & RR_ACH_OVER) rl_ach_presence("Between races");
    if (ev & RR_ACH_RACING) rr_ach_speed((int16_t)rr_read(0x10001842, 2), 250, "speed_250");
}

static const rr_game_t ace = {
    .test_nav = { RR_SHIFT_DOWN, RR_SHIFT_UP, RR_GAS },
    .name = "acedrive", .title = "Ace Driver", .cfg_file = "ad_controls.cfg", .nv_file = "ad_eeprom.nv", .entry = L_440,
    .prg = { "ad2_prguu.6d", "ad2_prgum.8d", "ad2_prglm.2d", "ad2_prgll.4d" },      /* ROM_LOAD32_BYTE offsets 0, 1, 2, 3 */
    .cg = { NULL, NULL, NULL, NULL, "ad1cg0.1a", "ad1cg1.2a", "ad1cg2.3a", "ad1cg3.5a" },   /* the four texture chips sit in the UPPER 8 MB */
    .ccrl = "ad1ccrl.1c", .ccrh = "ad1ccrh.2c", .tex_fixup = 1,             /* MAME init_tables: NAMCOS22_ACE_DRIVER */
    .pot = { { "ad1potl0.5b", "ad1potl1.4b" }, { "ad1potm0.5c", "ad1potm1.4c" }, { "ad1potu0.5d", "ad1potu1.4d" } },
    .pot_chips = 2,
    .snd_data = "ad1data.6r",
    .wav = { { "ad1wave0.10r", 0x000000 }, { "ad1wave2.10n", 0x100000 }, { "ad1wave1.10p", 0x200000 }, { "ad1wave3.10l", 0x300000 } },
    .gamma = { "rr1gam.2d", "rr1gam.3d", "rr1gam.4d" },
    .eeprom = NULL,                                   /* no default image in the set: the game initialises a blank EEPROM */
    .keycus_off = 3, .keycus_val = 0x0173,            /* namcos22_keycus_r: NAMCOS22_ACE_DRIVER, offset 3 */
    .steer_add = 2048, .gas_add = 992, .brake_add = 3008,   /* handle_driving_io: Ace Driver / Victory Lap steer + 2048 */
    .inputs_idle = 0xFFFF,                            /* INPUT_PORTS_START(acedrive): no cabinet field, every unused bit active-low 1; Motion-Stop 0x8000 idle */
    .steer_min = 0x200, .steer_max = 0xE00,           /* ADC.0 PORT_MINMAX(0x200, 0xe00) */
    .gas_max = 0x480, .brake_max = 0x240,             /* ADC.1 (0, 0x480), ADC.2 (0, 0x240) */
    .gas_delta = 120, .brake_delta = 80,              /* PORT_KEYDELTA(120) / (80) */
    .spin_pc = 0, .spin_op = 0,
    .hud_marks = ad_hud_marks, .n_hud_marks = 3,
    .debug = ace_debug, .ndebug = (int)(sizeof ace_debug / sizeof ace_debug[0]),
    .task_sp = 0x10000030, .task_sp_empty = 0x10000030,   /* A6-0x7FD0: the coroutine task stack (0x4C2C resets it to its own address) */
    .task_slot = 0x10000038,
    .zips = ace_zips, .nzips = 2, .roms = ace_roms, .nroms = (int)(sizeof ace_roms / sizeof ace_roms[0]),
    .select_addr = 0x10001D24, .select_vals = { 1 },   /* 1 from the transmission select through the class select, 0 in attract and the race */
    .log_file = "acedriver.log",                         /* A6-0x7FC8: the mode task's resume slot (0x4C36 / 0x4C48) */                       /* the master's busy-wait poll is not measured for this game yet */
    /* LINK PLAY (our fork): the cabinet number is A6-0x73FC = 0x10000C04 (0x2D222 copies it from the settings' 0x1000C18A); the
     * settings are EEPROM block 0x100 (magic 0x0141, read at 0x2C900; parsed at 0x2D14A: byte 0x11 -> 0x1000C18B), 8-bit checksum */
    .link_cab_addr = 0x10000C04, .link_ee_block = { 0x100, -1 }, .link_ee_byte = 0x11, .link_ee_sum8 = 1, .link_ee_init = ad_ee_init, .nlink_ee_init = 2,
    .ram_code_at = 0x10010000, .ram_code_rom = 0x60000, .ram_code_size = 0x10000,   /* its program 0x60000.. copied to work RAM (the linked race runs the other cars from it) */
    .supp_jump = ads_supp_jump,                       /* gen_supp/: the code gen/rr_lifted.c lacks (tools/supplement.sh) */
    .ghost = true, .ach_id = "acedrive", .achieve = ad_achieve,
};
const rr_game_t *g_rr_game = &ace;
