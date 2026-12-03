/* mx_game.c -- MOTOCROSS GO!'s table for the System 23 host (../s23/include/s23_game.h): MAME's motoxgo set (World, MG3 Ver. A), plain
 * System 23 (MAME machine s23: the clocks and interrupt routing of Time Crisis 2). The JVS I/O board is namco_asca3a, an ASCA-3 (H8/3334)
 * running asca-3a.ic14 ("ASCA-3;Ver2.02"), which the host models as Angler King's (io_asca3). Behind it on the JVS bus is the AMC board
 * (MAME namco_amc: an MB90611A running mg1prog0a.3a, ../s23/src/s23_amc.c), its program TRANSLATED (gen/mx_amc.c from
 * ../tools/f2mc16/f2mc_translate.py): without that board the game takes no coin, switch or control (PLAN.md T4). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <SDL2/SDL.h>
#include "s23_game.h"
#include "eng/ss22_input.h"
#include "eng/eng_cfg.h"

extern uint16_t s23_inputs, s23_analog_in[8];        /* ../s23/src: the cabinet's switches, the ASCA-3's analogue inputs */
/* the switches as ../s23/src/s23_h8.c reads them */
#define IN_COIN 0x0001
#define IN_SERVICE 0x0004
#define IN_TEST 0x0008
#define IN_TRIGGER 0x0010
#define IN_USR_UP 0x0040
#define IN_USR_DOWN 0x0080

/* THE CONTROLS (upstream 0.11.0's s23_input.c; here the game's own: s23_game.input). The ASCA-3's JVS inputs as MAME's motoxgo ports): the WHEEL axis (arrows / A D, either
 * stick, a raw wheel) LEANS the bike -- JVS_ANALOG_INPUT4 Bank -- and turns the handlebar a little with it -- JVS 1 Steering. MEASURED in a race
 * (2026-11-29): Bank is what turns the bike, Steering barely changes its line; a quarter of Bank's range (0xA000) is a firm, controllable turn at
 * 50-64 km/h, half (0xC000) already slews the bike sideways down to ~30 km/h, and Steering on top makes it worse. So a full stick is
 * `bike_lean` % of Bank's range (the settings file's bike_lean, default 30) and Steering half that -- the whole range made the lean violent
 * ("all over the place"). Pedal 1 the THROTTLE (JVS 2: 0x8000 rest ..
 * 0xFFFF), pedal 2 the BRAKE (JVS 3: 0x8000 rest .. 0x0000). Start, View, Select Up / Down on JVS_PLAYER1 (src/s23_h8.c asca3_switches). */
#define IN_VIEW      0x0200
static const ss22_action mx_actions[] = {
    { "Insert coin",   "coin",        SDL_SCANCODE_5,      SDL_SCANCODE_6,        IN_COIN,      0,                   SS22_PAD(SDL_CONTROLLER_BUTTON_BACK) },
    { "Start",         "start",       SDL_SCANCODE_1,      SDL_SCANCODE_RETURN,   IN_TRIGGER,   0,                   SS22_PAD(SDL_CONTROLLER_BUTTON_START) },
    { "View",          "view",        SDL_SCANCODE_V,      SDL_SCANCODE_C,        IN_VIEW,      0,                   SS22_PAD(SDL_CONTROLLER_BUTTON_Y) },
    { "Lean left",     "wheel_left",  SDL_SCANCODE_LEFT,   SDL_SCANCODE_A,        0,            SS22_AX_WHEEL_LEFT,  0 },
    { "Lean right",    "wheel_right", SDL_SCANCODE_RIGHT,  SDL_SCANCODE_D,        0,            SS22_AX_WHEEL_RIGHT, 0 },
    { "Throttle",      "gas",         SDL_SCANCODE_X,      SDL_SCANCODE_UP,       0,            SS22_AX_PEDAL1,      SS22_PAD(SDL_CONTROLLER_BUTTON_A) | SS22_PAD(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) },
    { "Brake",         "brake",       SDL_SCANCODE_Z,      SDL_SCANCODE_DOWN,     0,            SS22_AX_PEDAL2,      SS22_PAD(SDL_CONTROLLER_BUTTON_B) | SS22_PAD(SDL_CONTROLLER_BUTTON_LEFTSHOULDER) },
    { "Select up",     "op_up",       SDL_SCANCODE_PAGEUP,   SDL_SCANCODE_W,      IN_USR_UP,    0,                   SS22_PAD(SDL_CONTROLLER_BUTTON_DPAD_UP) },
    { "Select down",   "op_down",     SDL_SCANCODE_PAGEDOWN, SDL_SCANCODE_S,      IN_USR_DOWN,  0,                   SS22_PAD(SDL_CONTROLLER_BUTTON_DPAD_DOWN) },
    { "Service",       "service",     SDL_SCANCODE_9,      SDL_SCANCODE_UNKNOWN,  IN_SERVICE,   0,                   0 },
    { "Test",          "test",        SDL_SCANCODE_F2,     SDL_SCANCODE_UNKNOWN,  IN_TEST,      0,                   0 },
};
#define MX_PEDAL_MAX 64
static void mx_send_inputs(uint16_t pressed, unsigned wheel, unsigned gas, unsigned brake)
{
    s23_inputs = pressed;
    static int lean = -1;
    if (lean < 0) { lean = eng_cfg_int("bike_lean", 30); if (lean < 5) lean = 5; if (lean > 100) lean = 100; }
    const int w = (int)wheel - 0x1FF;                                        /* -0x1FE .. +0x200 */
    const long full = (long)w * 0x7FFF / 0x200;                               /* the stick, -0x7FFF..0x7FFF */
    s23_analog_in[3] = (uint16_t)(0x8000 + full * lean / 100);              /* Bank: the lean that turns the bike */
    s23_analog_in[0] = (uint16_t)(0x8000 + full * lean / 200);              /* Steering: the handlebar, half as much */
    { static int dbg = -1, n; if (dbg < 0) dbg = getenv("MX_INPUTLOG") != NULL;     /* MX_INPUTLOG=1: what the game is fed, and the pads, once a second */
      if (dbg && ++n % 60 == 0) {
          fprintf(stderr, "[MXIN] wheel %03X gas %2u brake %2u -> Steering %04X Bank %04X Throttle %04X Brake %04X buttons %04X", wheel, gas, brake,
                  s23_analog_in[0], s23_analog_in[3], (unsigned)(0x8000 + gas * 0x7FFFu / MX_PEDAL_MAX), (unsigned)(0x8000 - brake * 0x8000u / MX_PEDAL_MAX), pressed);
          for (int j = 0; j < SDL_NumJoysticks(); j++) if (SDL_IsGameController(j)) { SDL_GameController *c = SDL_GameControllerFromInstanceID(SDL_JoystickGetDeviceInstanceID(j));
              if (c) fprintf(stderr, "  pad%d LX %d LY %d RX %d LT %d RT %d", j, SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTX), SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTY),
                             SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_RIGHTX), SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERLEFT), SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERRIGHT)); }
          fprintf(stderr, "\n"); } }
    s23_analog_in[1] = (uint16_t)(0x8000 + gas * 0x7FFFu / MX_PEDAL_MAX);   /* Throttle */
    s23_analog_in[2] = (uint16_t)(0x8000 - brake * 0x8000u / MX_PEDAL_MAX); /* Brake */
}
static const ss22_input_game mx_input_game = {
    mx_actions, (int)(sizeof mx_actions / sizeof *mx_actions),
    0x001, 0x3FF, 0x1FF, 12,
    { MX_PEDAL_MAX, MX_PEDAL_MAX }, 8,
    { "Enter, then press the new key (Esc cancels)",
      "Arrows / A D / either stick lean (and steer); X or Up = throttle, Z or Down = brake; 1 / Enter = start, V = view. bike_lean = lean range %",
      "Pad: LT / RT lean left / right (the left stick too), A or RB throttle, B or LB brake, Start start, Y view, D-pad select. 5 = coin, F2 = test" },
    mx_send_inputs,
    IN_TEST, IN_SERVICE,
    true,                                     /* the handlebar motor (the AMC board's PPG, src/s23_amc.c) on a force-feedback wheel: Controls page */
    false,
    .triggers_steer = true,                   /* the pad's triggers LEAN the bike (the player's choice, 2026-11-29); throttle / brake on A / B */
};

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
static const char *const zips[] = { "motoxgo.zip", "namco_asca3a.zip", "namco_amc.zip" };   /* a split MAME set keeps the two boards' programs in their device zips */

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

const s23_game_t s23_game = {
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
    .input = &mx_input_game,
    .analog_init = { 0x8000, 0x8000, 0x8000, 0x8000, 0x0200 },   /* MAME motoxgo: analog_input<4> = 0x200 (FREEZE/RELAY; below = BANK ERR) */
};
