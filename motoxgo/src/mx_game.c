/* mx_game.c -- MOTOCROSS GO!'s table for the System 23 host (../s23/include/s23_game.h): MAME's motoxgo set (World, MG3 Ver. A), plain
 * System 23 (MAME machine s23: the clocks and interrupt routing of Time Crisis 2). The JVS I/O board is namco_asca3a, an ASCA-3 (H8/3334)
 * running asca-3a.ic14 ("ASCA-3;Ver2.02"), which the host models as Angler King's (io_asca3). Behind it on the JVS bus is the AMC board
 * (MAME namco_amc: an MB90611A running mg1prog0a.3a, ../s23/src/s23_amc.c), its program TRANSLATED (gen/mx_amc.c from
 * ../tools/f2mc16/f2mc_translate.py): without that board the game takes no coin, switch or control (PLAN.md T4). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "s23_game.h"

static const eng_rom_t chips[] = {
    { "mg3vera.ic2", 0x200000, NULL, NULL, 0x1BF06F00 }, { "mg3vera.ic1", 0x200000, NULL, NULL, 0xF5E6E25B },
    { "mg3vera.ic3", 0x80000, NULL, NULL, 0x9E3D46A8 },
    { "asca-3a.ic14", 0x40000, NULL, NULL, 0x8E9266E5 },
    { "mg1prog0a.3a", 0x20000, NULL, NULL, 0xB2B5BE8F },
    { "mg1mtah.2j", 0x800000, NULL, NULL, 0x845F4768 }, { "mg1mtal.2h", 0x800000, NULL, NULL, 0xFDAD0F0A },
    { "mg1cgll.4m", 0x800000, NULL, NULL, 0x175DFE34 }, { "mg1cglm.4k", 0x800000, NULL, NULL, 0xB3E648E7 },
    { "mg1cgum.4j", 0x800000, NULL, NULL, 0x46A77D73 },
    { "mg1ccrl.7f", 0x400000, NULL, NULL, 0x5372E300 }, { "mg1ccrh.7e", 0x200000, NULL, NULL, 0x2E77597D },
    { "mg1pt0h.7a", 0x400000, NULL, NULL, 0xC9BA1B47 }, { "mg1pt0l.7c", 0x400000, NULL, NULL, 0x3B9E95D3 },
    { "mg1pt1h.5a", 0x400000, NULL, NULL, 0x8D4F7097 }, { "mg1pt1l.5c", 0x400000, NULL, NULL, 0x0DD2F358 },
    { "mg1wavel.2c", 0x800000, NULL, NULL, 0xF78B1B4D }, { "mg1waveh.2a", 0x800000, NULL, NULL, 0x8CB73877 },
};
static const char *const zips[] = { "motoxgo.zip", "namco_asca3a.zip" };   /* a split MAME set keeps the I/O board's program in its device zip */

int s23_rom_read(const char *dir, const char *name, uint8_t *dst, size_t n);   /* ../s23/src/s23_rom.c */

/* the boot ROM (4 MB at 0x1FC00000): mg3vera.ic2 and .ic1 byte-interleaved, .ic2 first (MAME ROM_LOAD16_BYTE); NMON 0.8.7 and, 0x20000 on,
 * the game's ELF (tools/make_prog.py prints the layout) */
static int rom_boot(const char *dir, uint8_t *boot)
{
    uint8_t *a = malloc(0x200000), *b = malloc(0x200000);
    const int ok = a && b && s23_rom_read(dir, "mg3vera.ic1", a, 0x200000) && s23_rom_read(dir, "mg3vera.ic2", b, 0x200000);
    if (ok) for (size_t k = 0; k < 0x200000; k++) { boot[2 * k] = b[k]; boot[2 * k + 1] = a[k]; }
    free(a); free(b);
    return ok;
}
static void unswap(uint8_t *d, size_t n) { for (size_t k = 0; k + 1 < n; k += 2) { const uint8_t t = d[k]; d[k] = d[k + 1]; d[k + 1] = t; } }
/* the sub-CPU's (H8/3002) program: mg3vera.ic3, word-swapped (MAME ROM_LOAD16_WORD_SWAP) */
static int rom_sub(const char *dir, uint8_t *dst, size_t n)
{
    if (n < 0x80000 || !s23_rom_read(dir, "mg3vera.ic3", dst, 0x80000)) return 0;
    unswap(dst, 0x80000);
    return 1;
}
/* the I/O board's (H8/3334) program: the first n bytes of asca-3a.ic14 (256 KB; the code is in the first 8 KB) */
static int rom_io(const char *dir, uint8_t *dst, size_t n)
{
    uint8_t *all = malloc(0x40000);
    const int ok = all && n <= 0x40000 && s23_rom_read(dir, "asca-3a.ic14", all, 0x40000);
    if (ok) memcpy(dst, all, n);
    free(all);
    return ok;
}

/* the AMC board's (MB90611A) program: mg1prog0a.3a, 128 KB at 0xFE0000 */
static int rom_amc(const char *dir, uint8_t *dst, size_t n) { return n == 0x20000 && s23_rom_read(dir, "mg1prog0a.3a", dst, n); }
struct f2mc_cpu;
void mx_amc_run(struct f2mc_cpu *c);                 /* gen/mx_amc.c */
int mx_amc_run_check(const uint8_t *rom, uint32_t size);
void mx_amc_run_trap(struct f2mc_cpu *c) { void s23_amc_trap(struct f2mc_cpu *); s23_amc_trap(c); }

#include "../../s23/src/s23_c435.h"
/* THE POLYGON ALPHA FADES (the C404 polygon alpha, colour 0): the result screen and the attract's jet fly-over. MAME's rule fades every
 * polygon whose colour is not 0. The arcade footage of the result screen (lost race, 6th of 17) shows the rider, the bike and the mechanic
 * solid in front of a darkened stadium under a black sky: entries a few metres from the camera (view-space translation under 16384: the
 * people and the bike stand ~3000 away, the stadium's pieces 80000 and more) stay solid. Not the sky-and-ground dome (model 411), which is
 * placed AT the camera (translation 0, 0, 0): it fades with the rest -- the result screen's sky goes black, and on the jet fly-over the sky
 * and the desert dissolve evenly with the mountains (the footage), where kept solid they stayed bright and then vanished at once */
static int mx_alpha_entry(const void *entry)
{
    const s23_render_entry *e = entry;
    if (e->v[0] == 0 && e->v[1] == 0 && e->v[2] == 0) return 1;
    const double x = e->v[0], y = e->v[1], z = e->v[2];
    return x * x + y * y + z * z > 16384.0 * 16384.0;
}

/* WIDESCREEN: the attract's Top 6 pages lie on a checkered floor of tiles (model 14291, a 5 x 5 grid the game scrolls), made for the
 * 4:3 view -- in 16:9 the far top right corner showed the black past the grid. With a wide picture, one more ring of tiles around the grid
 * (the same lattice: the steps between neighbouring tiles, the same matrix), so the floor reaches the wide edges. 4:3: untouched. */
#define MX_FLOOR_TILE 14291
static void mx_list_hook(void *lv)
{
    int s23_gl_wide(void); if (s23_gl_wide() <= 0) return;
    s23_render_list *l = (s23_render_list *)lv;
    int idx[64], n = 0;
    for (int i = 0; i < l->count && n < 64; i++) if (l->e[i].type == S23_RE_MODEL && l->e[i].model == MX_FLOOR_TILE) idx[n++] = i;
    if (n < 4) return;
    const s23_render_entry *e0 = &l->e[idx[0]];
    int32_t a[3] = { 0, 0, 0 }, b[3] = { 0, 0, 0 };   /* the two lattice steps: to the next tile of the column, to the next column (same row) */
    int ka = -1, kb = -1; long bd = 0;
    for (int k = 1; k < n; k++) { const s23_render_entry *e = &l->e[idx[k]];
        if (e->v[0] == e0->v[0]) { if (ka < 0) ka = k; continue; }
        const long d = (long)abs(e->v[0] - e0->v[0]) * 4 + labs((long)(e->v[1] - e0->v[1])) + labs((long)(e->v[2] - e0->v[2]));
        if (kb < 0 || d < bd) { kb = k; bd = d; } }
    if (ka < 0 || kb < 0) return;
    for (int c = 0; c < 3; c++) { a[c] = l->e[idx[ka]].v[c] - e0->v[c]; b[c] = l->e[idx[kb]].v[c] - e0->v[c]; }
    int32_t have[192][3]; int nh = 0;
    for (int k = 0; k < n; k++) { for (int c = 0; c < 3; c++) have[nh][c] = l->e[idx[k]].v[c]; nh++; }
    const int base = n;
    for (int k = 0; k < base; k++)
        for (int da = -1; da <= 1; da++) for (int db = -1; db <= 1; db++) {
            if (!da && !db) continue;
            int32_t q[3]; for (int c = 0; c < 3; c++) q[c] = l->e[idx[k]].v[c] + da * a[c] + db * b[c];
            int dup = 0; for (int h = 0; h < nh && !dup; h++) dup = abs(have[h][0] - q[0]) < 16 && abs(have[h][1] - q[1]) < 16 && abs(have[h][2] - q[2]) < 16;
            if (dup || nh >= 192 || l->count >= S23_RENDER_MAX) continue;
            s23_render_entry c = l->e[idx[k]]; memcpy(c.v, q, sizeof q);
            l->e[l->count++] = c;
            memcpy(have[nh++], q, sizeof q);
        }
}

#include "eng_ui.h"
extern const eng_ui_page ff_link_page;            /* the Network page (../finfurl/src/ff_link.c) */
extern const s23_link_ops ff_link_ops;            /* the cabinet link: up to 4 cabinets on the C422 ring (../finfurl/src/ff_link.c) */
static void mx_menu_pages(void) { eng_ui_add_page(&ff_link_page); }

const s23_game_t s23_game = {
    .normal_signed = 1,                           /* the light on rounded surfaces (s23_game.h) */
    .title = "Motocross Go!", .tag = "motoxgo", .window_title = "Motocross Go!", .mame_set = "motoxgo",
    .io_asca3 = 1,                                /* the JVS board an ASCA-3 (MAME namco_asca_3a_device = namco_asca_3_device + its ROM) */
    .zip_help = "MAME's motoxgo.zip (Motocross Go!, World, MG3 Ver. A) and namco_asca3a.zip",
    .zips = zips, .nzips = (int)(sizeof zips / sizeof zips[0]), .chips = chips, .nchips = (int)(sizeof chips / sizeof chips[0]),
    .clock = 169344000u,                          /* BUSCLOCK * 5 (MAME s23) */
    .px_num = 200, .px_den = 1323,                /* 25.6 MHz / 169.344 MHz */
    .sub_div = 10,                                /* 16.9344 MHz */
    .io_num = 64, .io_den = 735,                  /* 14.7456 MHz */
    .c352_div = 1920,                             /* 88200 Hz */
    .ip = { [S23_SRC_VBLANK] = S23_IP(0), [S23_SRC_C361] = S23_IP(1), [S23_SRC_SUB] = S23_IP(1), [S23_SRC_C435] = S23_IP(2),
            [S23_SRC_C422] = S23_IP(3), [S23_SRC_TIMER] = S23_IP(5) },   /* System 23's routing, as Time Crisis 2 */
    .boot_size = 0x400000, .rom_boot = rom_boot, .rom_sub = rom_sub, .rom_io = rom_io, .io_rom_size = 0x4000, .c417_status = 0x008E, .depth_default = 0,
    .gun_x0 = 0, .gun_xw = 1023, .gun_y0 = 0, .gun_yh = 1023,
    .data_rom = { { "mg1mtah.2j", "mg1mtal.2h" }, { NULL, NULL } },
    .npt = 2, .pt_rom = { { "mg1pt0h.7a", "mg1pt0l.7c" }, { "mg1pt1h.5a", "mg1pt1l.5c" } },
    .ccrl = "mg1ccrl.7f", .ccrh = "mg1ccrh.7e", .cg = { "mg1cgll.4m", "mg1cglm.4k", "mg1cgum.4j", NULL },
    .wave = { "mg1wavel.2c", "mg1waveh.2a" },
    .rom_amc = rom_amc, .amc_run = mx_amc_run, .amc_check = mx_amc_run_check,
    .controls = S23_CTL_BIKE,
    .rec_analog = 4,                              /* the recording keeps steering, throttle, brake and bank (s23_input.c mx_send_inputs) */
    .pfade_fog_only = 1,                          /* "JOIN THE RACE!": its title and countdown not tinted by the polygon fade (s23_game.h) */
    .link = &ff_link_ops, .menu_pages = mx_menu_pages,   /* linked: up to 4 cabinets on the C422 ring (the game numbers them itself,
                                                   * 0x8005E388 -> RAM 0x80118D56); its Network page */
    .alpha_entry = mx_alpha_entry,                /* the polygon alpha fades: not the rider, bike and mechanic on the result screen */
    .list_hook = mx_list_hook,                    /* widescreen: the Top 6 pages' checkered floor out to the wide edges */
    .cmode1_over_text = 1,                        /* the film's letter masks over the film (../s23/include/s23_game.h) */
    .beam_plain = 1,                              /* the attract film: the beam counter as a plain line count (../s23/include/s23_game.h) */
    .beam_wait_lo = 0x8005BF38u, .beam_wait_hi = 0x8005BF38u, .beam_wait_ra = 0x80000C3Cu,   /* the main loop's "wait for line 520"
                                                   * (0x80000C34) calls 0x8005BF30 (read the counter until two reads agree) back to back: ~260000
                                                   * reads a frame in the race, the PC held at 50-56 fps. Only that caller, only the first read: a
                                                   * repeat within 256 cycles on the same line is fast-forwarded to the next line (../s23/src/s23_screen.c
                                                   * poll_skip; the same cycles pass). The boot's data ROM check calls it too, between items: skipped
                                                   * there, it took 300 frames longer */
    .analog_init = { 0x8000, 0x8000, 0x8000, 0x8000, 0x0200 },   /* MAME motoxgo: analog_input<4> = 0x200 (FREEZE/RELAY; below = BANK ERR) */
};

/* RECOMP ACHIEVEMENTS (docs/achievements-checklist.md; the list: packaging/achievements/motoxgo.json) */
#include "s23_ach.h"
static void ach_frame(void)   /* 0x1198DE the game's step: 29 racing (11 linked), 30 / 12 over the line (36B1C), 31 / 13 the time ran out (36C0C); 1.5 s after the line it goes to 15 when the place was 1, else 17 (36BDC); 0x119530 the place */
{
    static int was; const int s = (int)s23_a16(0x1198DE), race = s == 29 || s == 11, was_race = was == 29 || was == 11;
    if (race && !was_race) { rl_ach_event("race_start"); rl_ach_presence("Racing"); }
    if ((s == 30 || s == 12) && was_race) rl_ach_event("finish");
    if (s == 15 && (was == 30 || was == 12)) rl_ach_event("win");
    if (was_race && !race) rl_ach_presence("Between races");
    eng_leader(race, (int)s23_a16(0x119530));
    was = s;
}
const s23_ach_t s23_ach = { "motoxgo", ach_frame };
