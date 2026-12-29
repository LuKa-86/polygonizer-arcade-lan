/* tc2_game.c -- TIME CRISIS II's table for the System 23 host (include/s23_game.h): MAME's timecrs2 set (US, TSS3 Ver. B), System 23. */
#include <stdio.h>
#include "eng_ui.h"
#include "eng_cfg.h"
#include <stdlib.h>
#include <string.h>
#include "s23_game.h"

static const eng_rom_t chips[] = {
    { "tss3verb.1", 0x200000, NULL, NULL, 0x6E3F232B }, { "tss3verb.2", 0x200000, NULL, NULL, 0xC7BE691F },
    { "tss1vera.3", 0x80000, NULL, NULL, 0x41E41994 },  { "tssioprog.ic3", 0x40000, NULL, NULL, 0xEDAD4538 },
    { "tss1ccrh.7e", 0x200000, NULL, NULL, 0xF998DE1A }, { "tss1ccrl.7f", 0x400000, NULL, NULL, 0x3A325FE7 },
    { "tss1cgll.4m", 0x800000, NULL, NULL, 0x18433AAA }, { "tss1cglm.4k", 0x800000, NULL, NULL, 0x669974C2 },
    { "tss1cgum.4j", 0x800000, NULL, NULL, 0xC22739E1 }, { "tss1cguu.4f", 0x800000, NULL, NULL, 0x76924E04 },
    { "tss1mtah.2j", 0x800000, NULL, NULL, 0x697C26ED }, { "tss1mtal.2h", 0x800000, NULL, NULL, 0xBFC79190 },
    { "tss1mtbh.2m", 0x800000, NULL, NULL, 0x82582776 }, { "tss1mtbl.2f", 0x800000, NULL, NULL, 0xE648BEA4 },
    { "tss1pt0h.7a", 0x400000, NULL, NULL, 0xCDBE0BA8 }, { "tss1pt0l.7c", 0x400000, NULL, NULL, 0x896F0FB4 },
    { "tss1pt1h.5a", 0x400000, NULL, NULL, 0x63647596 }, { "tss1pt1l.5c", 0x400000, NULL, NULL, 0x5A09921F },
    { "tss1pt2h.4a", 0x400000, NULL, NULL, 0x9B06E22D }, { "tss1pt2l.4c", 0x400000, NULL, NULL, 0x4B230D79 },
    { "tss1waveh.2a", 0x800000, NULL, NULL, 0x5C8758B4 }, { "tss1wavel.2c", 0x800000, NULL, NULL, 0xDEAEAD26 },
};
static const char *const zips[] = { "timecrs2.zip", "namco_tssio.zip" };   /* a split MAME set keeps the I/O board's program in its device zip */

int s23_rom_read(const char *dir, const char *name, uint8_t *dst, size_t n);   /* src/s23_rom.c */

/* the boot image (4 MB at 0x1FC00000): tss3verb.2 and .1 byte-interleaved, .2 first */
static int rom_boot(const char *dir, uint8_t *boot)
{
    uint8_t *a = malloc(0x200000), *b = malloc(0x200000);
    const int ok = a && b && s23_rom_read(dir, "tss3verb.1", a, 0x200000) && s23_rom_read(dir, "tss3verb.2", b, 0x200000);
    if (ok) for (uint32_t k = 0; k < 0x200000; k++) { boot[2 * k] = b[k]; boot[2 * k + 1] = a[k]; }
    free(a); free(b);
    return ok;
}
/* the sub-CPU's (H8/3002) program: tss1vera.3 is stored word-swapped (MAME ROM_LOAD16_WORD_SWAP) */
static int rom_sub(const char *dir, uint8_t *dst, size_t n)
{
    if (n < 0x80000 || !s23_rom_read(dir, "tss1vera.3", dst, 0x80000)) return 0;
    for (uint32_t k = 0; k < 0x80000; k += 2) { const uint8_t t = dst[k]; dst[k] = dst[k + 1]; dst[k + 1] = t; }
    return 1;
}
/* the I/O board's (H8/3334) program, as it is: its first n bytes (the H8/3334 maps 16 KB of it) */
static int rom_io(const char *dir, uint8_t *dst, size_t n)
{
    uint8_t *all = malloc(0x40000);
    const int ok = all && n <= 0x40000 && s23_rom_read(dir, "tssioprog.ic3", all, 0x40000);
    if (ok) memcpy(dst, all, n);
    free(all);
    return ok;
}

static void menu_pages(void), story_frame(void);
static int tc2_wide_stretch(int model) { return model == 3478; }   /* the cut-scenes' sliding black bars */

const s23_game_t s23_game = {
    .normal_signed = 1,                           /* the light on rounded surfaces (s23_game.h) */
    .title = "Time Crisis 2", .tag = "tc2", .window_title = "Time Crisis II", .mame_set = "timecrs2",
    .speech_voices = 0x80000000u,                 /* voice 31: every call-out (banks 0x94-0xB8, full volume on all four outputs) */
    .zip_help = "MAME's timecrs2.zip (Time Crisis II, US TSS3 Ver. B)",
    .zips = zips, .nzips = 2, .chips = chips, .nchips = (int)(sizeof chips / sizeof chips[0]),
    .twin = 1, .evo2 = 0,
    .clock = 169344000u,                          /* BUSCLOCK * 5 */
    .px_num = 200, .px_den = 1323,                /* 25.6 MHz / 169.344 MHz */
    .sub_div = 10,                                /* 16.9344 MHz */
    .io_num = 64, .io_den = 735,                  /* 14.7456 MHz */
    .c352_div = 1920,                             /* 88200 Hz */
    .ip = { [S23_SRC_VBLANK] = S23_IP(0), [S23_SRC_C361] = S23_IP(1), [S23_SRC_SUB] = S23_IP(1), [S23_SRC_C435] = S23_IP(2),
            [S23_SRC_C422] = S23_IP(3), [S23_SRC_TIMER] = S23_IP(5) },
    .boot_size = 0x400000, .rom_boot = rom_boot, .rom_sub = rom_sub, .rom_io = rom_io, .io_rom_size = 0x4000, .c417_status = 0x008E, .depth_default = 1, .no_hud_shift = 1 /* a shot's spark is flat like a HUD piece: it was pushed out of place near the sides */, .gun_x0 = 91, .gun_xw = 733, .gun_y0 = 38, .gun_yh = 247,
    .data_rom = { { "tss1mtah.2j", "tss1mtal.2h" }, { "tss1mtbh.2m", "tss1mtbl.2f" } },
    .npt = 3, .pt_rom = { { "tss1pt0h.7a", "tss1pt0l.7c" }, { "tss1pt1h.5a", "tss1pt1l.5c" }, { "tss1pt2h.4a", "tss1pt2l.4c" } },
    .ccrl = "tss1ccrl.7f", .ccrh = "tss1ccrh.7e", .cg = { "tss1cgll.4m", "tss1cglm.4k", "tss1cgum.4j", "tss1cguu.4f" },
    .wave = { "tss1wavel.2c", "tss1waveh.2a" }, .menu_pages = menu_pages, .vblank_inputs = story_frame, .wide_stretch = tc2_wide_stretch,
};

/* RECOMP ACHIEVEMENTS (docs/achievements-checklist.md; the list: packaging/achievements/timecrs2.json) */
#include "s23_ach.h"
/* A SOLO GAME'S FIRST STAGE AND AREA (Esc menu > Stages; practice): a game begins at the scene its player's entry in the table at 0x2F3FEC points to: 0x5100
 * and 0x5101 (left and right seat) for a solo game, 0x0100 and 0x0101 for a linked one, stage and area in bits 10-11 and 8-9. The scenes of the other
 * stages and areas go in there; a linked game's stay as they are, or the two machines could start apart. 0, 0 = as the arcade. */
static int story = -1, story_ar = -1;
static int story_get(int *v, const char *env, const char *key) { if (*v < 0) { const char *e = getenv(env); *v = e ? atoi(e) : eng_cfg_int(key, 0); if (*v < 0 || *v > 2) *v = 0; } return *v; }
static int story_stage(void) { return story_get(&story, "TC2_STORY", "story_stage"); }
static int story_area(void) { return story_get(&story_ar, "TC2_AREA", "story_area"); }
/* AT ONCE: a change in the menu (or its "Start here now") counts as the menu closes. In a solo game screen 5 (0x2CED8C), which sets a game up from the
 * table, runs again; from anywhere else the coins go in and SOLO PLAY is shot for the player, as by hand. 0x2F3FD0 is 1 in a solo game, 2 in a linked one,
 * which is left alone. TC2_JUMP=frame:stage:area (tests). */
extern uint16_t s23_inputs, g_ss22_gun_x, g_ss22_gun_y; extern bool g_ss22_gun_off;
static bool go_now; static int at_stage = -1, at_area;
static void story_go(void)
{
    static long n, t, jf = -2; static int js, ja; static bool chosen;
    if (jf == -2) { const char *e = getenv("TC2_JUMP"); jf = -1; if (e) sscanf(e, "%ld:%d:%d", &jf, &js, &ja); }
    if (++n == jf) { story = js; story_ar = ja; go_now = true; }
    if (at_stage < 0) { at_stage = story_stage(); at_area = story_area(); }
    if (eng_ui_is_open()) { t = 0; chosen = false; return; }
    if (at_stage != story_stage() || at_area != story_area()) { at_stage = story_stage(); at_area = story_area(); go_now = true; }
    if (!go_now) { t = 0; chosen = false; return; }
    const uint32_t screen = s23_a32(0x2CED8C), players = s23_a32(0x2F3FD0);
    if (screen == 6 && players) {
        if (players == 2) eng_ui_set_hint("The stage and area are for solo games", 240);
        else if (!chosen) s23_wr16(0x2CED8E, 2, 5);
        go_now = false;
    } else if (screen == 0x0F) {                                             /* SELECT GAME MODE */
        chosen = true; g_ss22_gun_off = false;
        g_ss22_gun_x = (uint16_t)(s23_game.gun_x0 + 0.45 * s23_game.gun_xw); g_ss22_gun_y = (uint16_t)(s23_game.gun_y0 + 0.66 * s23_game.gun_yh);
        if (t % 30 < 4) s23_inputs |= 0x10;
    } else if (!chosen && t % 40 < 6) s23_inputs |= 1;
    if (++t > 1800) go_now = false;                                          /* it did not come to a game: the player has the cabinet */
}
static void story_frame(void)
{
    story_go();
    static const uint32_t scene[9] = { 0x801399CC, 0x8013ADC4, 0x8013BAE4, 0x8013EF80, 0x8014003C, 0x80140F84, 0x8014598C, 0x80146BE4, 0x8014745C };   /* the left seat's; the right's is the next record, 0x5C on */
    for (uint32_t seat = 0; seat < 2; seat++) {
        const uint32_t at = 0x2F3FEC + 4 * seat, now = s23_a32(at), want = scene[story_stage() * 3 + story_area()] + 0x5C * seat;
        for (int i = 0; now != want && i < 9; i++) if (now == scene[i] + 0x5C * seat) { s23_wr16(at, 2, want >> 16); s23_wr16(at + 2, 2, want & 0xFFFF); break; }
    }
}
static int st_rows(void) { return 3; }
static bool st_val(int r) { return r < 2; }                                  /* (Start here now is a button) */
static void st_text(int r, char *l, size_t ln, char *v, size_t vn) { if (r == 2) { snprintf(l, ln, "Start here now"); *v = 0; return; } snprintf(l, ln, r ? "Area" : "Stage"); snprintf(v, vn, "%d", (r ? story_area() : story_stage()) + 1); }
static void st_change(int r, int dir)
{
    if (r == 2) { if (!dir) { go_now = true; eng_ui_set_open(false); } }
    else if (r) eng_cfg_set_int("story_area", story_ar = (story_area() + (dir < 0 ? 2 : 1)) % 3);
    else eng_cfg_set_int("story_stage", story = (story_stage() + (dir < 0 ? 2 : 1)) % 3);
}
static void st_notes(void (*line)(const char *, ...))
{
    line(story_stage() || story_area() ? "Solo games start at stage %d, area %d." : "Solo games start at the beginning, as in the arcade.", story_stage() + 1, story_area() + 1);
    line("Change it and close this menu: you go straight there.");
    line(story_stage() || story_area() ? "This is for practice: no achievements. Linked games start at the beginning." : "Linked games always start at the beginning.");
}
static const eng_ui_page st_page = { NULL, 420, 140, 0, st_rows, st_val, NULL, st_text, st_change, st_notes };
static void menu_pages(void) { eng_ui_add_page(&st_page); }

/* 0x2CED8C the screen (0x0B the demo, 0x0F choosing the mode, 5 a game set up, 6 played), 0x2F43E8 the score, 0x2F3FDC the stage and 0x2F3FE0 the area, both from 1 */
static void ach_frame(void)
{
    s23_hold(0, 0x2F4402, 1);   /* practice: the clock stands still */
    static int in, place, score[3];
    const int mode = (int)s23_a32(0x2CED8C), now = (int)(s23_a32(0x2F3FDC) * 3 + s23_a32(0x2F3FE0) - 3), sc = (int)s23_a32(0x2F43E8);
    if (mode == 0x0B || mode == 0x0F) { if (in) rl_ach_presence("Between games"); in = 0; }
    if (mode != 6) return;
    if (!in) { if (now != 1 || story_stage() || story_area()) return; in = 1; place = now; score[0] = score[1] = score[2] = sc; rl_ach_event("game_start"); rl_ach_presence("On the mission"); }
    eng_ach_mark(&place, now, 2, "area_clear");
    eng_ach_mark(&score[0], sc, 3000, "score_3000"); eng_ach_mark(&score[1], sc, 10000, "score_10000"); eng_ach_mark(&score[2], sc, 30000, "score_30000");
}
const s23_ach_t s23_ach = { "timecrs2", ach_frame };
