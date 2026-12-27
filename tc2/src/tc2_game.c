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
    .wave = { "tss1wavel.2c", "tss1waveh.2a" }, .menu_pages = menu_pages, .vblank_inputs = story_frame,
};

/* RECOMP ACHIEVEMENTS (docs/achievements-checklist.md; the list: packaging/achievements/timecrs2.json) */
#include "s23_ach.h"
/* A SOLO GAME'S FIRST STAGE (Esc menu > Stages; practice): a game begins at the scene its player's entry in the table at 0x2F3FEC points to: 0x5100 and
 * 0x5101 (left and right seat) for a solo game, 0x0100 and 0x0101 for a linked one, stage and area in bits 10-11 and 8-9. The scenes of stages 2 and 3
 * go in there; a linked game's stay as they are, or the two machines could start apart. 0 = stage 1, as the arcade. */
static int story = -1;
static int story_stage(void) { if (story < 0) { const char *e = getenv("TC2_STORY"); story = e ? atoi(e) : eng_cfg_int("story_stage", 0); if (story < 0 || story > 2) story = 0; } return story; }
static void story_frame(void)
{
    static const uint32_t scene[3][2] = { { 0x801399CC, 0x80139A28 }, { 0x8013EF80, 0x8013EFDC }, { 0x8014598C, 0x801459E8 } };
    for (int seat = 0; seat < 2; seat++) {
        const uint32_t at = 0x2F3FEC + 4 * (uint32_t)seat, now = s23_a32(at), want = scene[story_stage()][seat];
        if (now != want && (now == scene[0][seat] || now == scene[1][seat] || now == scene[2][seat])) { s23_wr16(at, 2, want >> 16); s23_wr16(at + 2, 2, want & 0xFFFF); }
    }
}
static int st_rows(void) { return 1; }
static void st_text(int r, char *l, size_t ln, char *v, size_t vn) { (void)r; snprintf(l, ln, "Solo game starts at"); snprintf(v, vn, story_stage() ? "stage %d (practice)" : "stage %d (as the arcade)", story_stage() + 1); }
static void st_change(int r, int dir) { (void)r; story = (story_stage() + (dir < 0 ? 2 : 1)) % 3; eng_cfg_set_int("story_stage", story); }
static void st_notes(void (*line)(const char *, ...)) { line("Counts from the next solo game. No achievements from stage 2 or 3."); line("Linked games always start at stage 1."); }
static const eng_ui_page st_page = { NULL, 420, 140, 0, st_rows, NULL, NULL, st_text, st_change, st_notes };
static void menu_pages(void) { eng_ui_add_page(&st_page); }

/* 0x2CED8C the screen (0x0B the demo, 0x0F choosing the mode, 5 a game set up, 6 played), 0x2F43E8 the score, 0x2F3FDC the stage and 0x2F3FE0 the area, both from 1 */
static void ach_frame(void)
{
    s23_hold(0, 0x2F4402, 1);   /* practice: the clock stands still */
    static int in, place, score[3];
    const int mode = (int)s23_a32(0x2CED8C), now = (int)(s23_a32(0x2F3FDC) * 3 + s23_a32(0x2F3FE0) - 3), sc = (int)s23_a32(0x2F43E8);
    if (mode == 0x0B || mode == 0x0F) { if (in) rl_ach_presence("Between games"); in = 0; }
    if (mode != 6) return;
    if (!in) { if (now != 1 || story_stage()) return; in = 1; place = now; score[0] = score[1] = score[2] = sc; rl_ach_event("game_start"); rl_ach_presence("On the mission"); }
    eng_ach_mark(&place, now, 2, "area_clear");
    eng_ach_mark(&score[0], sc, 3000, "score_3000"); eng_ach_mark(&score[1], sc, 10000, "score_10000"); eng_ach_mark(&score[2], sc, 30000, "score_30000");
}
const s23_ach_t s23_ach = { "timecrs2", ach_frame };
