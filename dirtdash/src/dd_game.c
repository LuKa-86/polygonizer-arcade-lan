/*
 * dd_game.c -- Dirt Dash (Namco 1995, Super System 22, MAME `dirtdash` family, World DT2 Ver.A = `dirtdasha`) as a table for the shared
 * Super 22 host (engine/ss22_run.c, ss22_board.c, ss22_dsp.c, ss22_snd.c, ss22_video.c, ss22_input.c, ss22_host.c). Everything here is
 * what is Dirt Dash's: its ROM chips, how its program image is laid out, the keycus answer, the sound board's wiring, the cabinet's
 * controls and the scripted play a test run feeds them. The program itself is gen/dd_lifted.c (tools/namco22/lift.py); its master DSP and
 * sound programs are translated at build time (gen/dd_c25.c, gen/dd_snd_driver.c).
 *
 * The ROM chip list is tools/setup_roms.py's REQUIRED (World, DT2 Ver.A): names and sizes, checked before anything is written.
 * dirtdash.zip is the whole set (the DSP BIOS, c71.bin, is built into the engine: engine/c25/c71_bios.c); the program is its dirtdasha/ sub-folder (World DT2 Ver.A), NOT
 * dirtdashj/ (Japan).
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "ss22_game.h"
#include "ss22_input.h"
#include "../../engine/eng_ffb.h"
#include "dd_lifted.h"

bool dd_c25_exec(c71_t *d, int pc);          /* gen/dd_c25.c */

static const eng_rom_t k_roms[] = {
    {"dt1ccrh.1d", 0x80000},
    {"dt1ccrl.3d", 0x200000},
    {"dt1cg0.8d", 0x200000},
    {"dt1cg1.10d", 0x200000},
    {"dt1cg2.12d", 0x200000},
    {"dt1cg3.13d", 0x200000},
    {"dt1cg4.14d", 0x200000},
    {"dt1cg5.16d", 0x200000},
    {"dt1cg6.18d", 0x200000},
    {"dt1cg7.19d", 0x200000},
    {"dt1dataa.8k", 0x80000},
    {"dt1ptrl0.18k", 0x80000},
    {"dt1ptrl1.16k", 0x80000},
    {"dt1ptrl2.15k", 0x80000},
    {"dt1ptrm0.18j", 0x80000},
    {"dt1ptrm1.16j", 0x80000},
    {"dt1ptrm2.15j", 0x80000},
    {"dt1ptru0.18f", 0x80000},
    {"dt1ptru1.16f", 0x80000},
    {"dt1ptru2.15f", 0x80000},
    {"dt1scg0.12f", 0x200000},
    {"dt1scg1.10f", 0x200000},
    {"dt1wavea.2l", 0x400000},
    {"dt1waveb.1l", 0x400000},
    {"dt2vera.1", 0x200000, "dirtdasha/dt2vera.1"},          /* World DT2 Ver.A: MAME's dirtdasha, a sub-folder of dirtdash.zip */
    {"dt2vera.2", 0x200000, "dirtdasha/dt2vera.2"},
};
#define NROMS ((int)(sizeof k_roms / sizeof k_roms[0]))

/* ---- ROM images --------------------------------------------------------------------------- */
static bool dd_load_program(const char *dir)
{
    /* MAME ROM_LOAD32_WORD_SWAP: dt2vera.2 -> the high 16-bit word of every long, dt2vera.1 -> the low word, the two bytes of each
     * file's words swapped (the chips are little-endian 16-bit, the 68020 big-endian) */
    static const char *const half[2] = { "dt2vera.2", "dt2vera.1" };
    for (int h = 0; h < 2; h++) {
        char p[1024]; snprintf(p, sizeof p, "%s/%s", dir, half[h]);
        FILE *f = fopen(p, "rb");
        if (!f) { fprintf(stderr, "cannot open %s\n", p); return false; }
        for (uint32_t i = 0; i < SS22_ROM_SIZE / 4; i++) {
            int lo = fgetc(f), hi = fgetc(f);
            if (lo == EOF || hi == EOF) { fclose(f); fprintf(stderr, "short %s\n", p); return false; }
            g_ss22.rom[i * 4 + (uint32_t)h * 2]     = (uint8_t)hi;
            g_ss22.rom[i * 4 + (uint32_t)h * 2 + 1] = (uint8_t)lo;
        }
        fclose(f);
    }
    return true;
}

/* Dirt Dash's set has no default EEPROM image (Tokyo Wars' has one): MAME starts a game with no nvram file from a blank 2864, and the
 * game formats it itself. What "blank" reads as is DD_EEPROM_FILL (default 0xFF), checked against MAME's own reads by the T3 trace. */
static bool dd_load_eeprom(const char *dir)
{
    (void)dir;
    const char *e = getenv("DD_EEPROM_FILL");
    memset(g_ss22.eeprom, e ? (int)strtol(e, NULL, 0) : 0xFF, SS22_EEPROM_SIZE);
    return true;
}


static const ss22_board_cfg dd_board = { "DD", 0, 0x01A2, dd_load_program, dd_load_eeprom };      /* keycus: unit 0 answers 0x01A2 (NAMCOS22_DIRT_DASH) */

/* the cabinet: coin, service, test, View Change (also confirms the menus), Shift Up / Shift Down, Motion-Stop, the steering wheel (ADC 0,
 * 1..0x3FF), the gas pedal (ADC 1, 0..0x140) and the brake pedal (ADC 2, 0..0x100); keys ramp like MAME's KEYDELTA (12 on the wheel, 40 on the pedals) */
#define IN_COIN    0x0001
#define IN_SERVICE 0x0004
#define IN_TEST    0x0008
#define IN_VIEW    0x0010        /* View Change (also confirms the stage / car menus, with the gas pedal) */
#define IN_SHIFTUP 0x0020
#define IN_SHIFTDN 0x0040
#define IN_MOTION  0x0080        /* Motion-Stop (the deluxe cabinet's motion cut-out) */
static const ss22_action actions[] = {
    { "Insert coin",           "coin",        SDL_SCANCODE_5,      SDL_SCANCODE_6,        IN_COIN,    0,                   SS22_PAD(SDL_CONTROLLER_BUTTON_BACK) },
    { "View / select",         "view",        SDL_SCANCODE_C,      SDL_SCANCODE_RETURN,   IN_VIEW,    0,                   SS22_PAD(SDL_CONTROLLER_BUTTON_START) | SS22_PAD(SDL_CONTROLLER_BUTTON_A) },
    { "Service",               "service",     SDL_SCANCODE_9,      SDL_SCANCODE_UNKNOWN,  IN_SERVICE, 0,                   0 },
    { "Test",                  "test",        SDL_SCANCODE_F2,     SDL_SCANCODE_UNKNOWN,  IN_TEST,    0,                   0 },
    { "Wheel left",            "wheel_left",  SDL_SCANCODE_LEFT,   SDL_SCANCODE_A,        0,          SS22_AX_WHEEL_LEFT,  0 },
    { "Wheel right",           "wheel_right", SDL_SCANCODE_RIGHT,  SDL_SCANCODE_D,        0,          SS22_AX_WHEEL_RIGHT, 0 },
    { "Gas pedal",             "gas",         SDL_SCANCODE_X,      SDL_SCANCODE_UP,       0,          SS22_AX_PEDAL1,      0 },
    { "Brake pedal",           "brake",       SDL_SCANCODE_Z,      SDL_SCANCODE_DOWN,     0,          SS22_AX_PEDAL2,      0 },
    { "Shift up",              "shift_up",    SDL_SCANCODE_E,      SDL_SCANCODE_LCTRL,    IN_SHIFTUP, 0,                   SS22_PAD(SDL_CONTROLLER_BUTTON_Y) | SS22_PAD(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) },
    { "Shift down",            "shift_down",  SDL_SCANCODE_Q,      SDL_SCANCODE_LALT,     IN_SHIFTDN, 0,                   SS22_PAD(SDL_CONTROLLER_BUTTON_X) | SS22_PAD(SDL_CONTROLLER_BUTTON_LEFTSHOULDER) },
    { "Motion stop",           "motion_stop", SDL_SCANCODE_M,      SDL_SCANCODE_UNKNOWN,  IN_MOTION,  0,                   SS22_PAD(SDL_CONTROLLER_BUTTON_B) },
};
/* STEERING HELP (Esc menu > Dirt Dash; `steer_help` in dd_controls.cfg): the game adds steering of its own past two thirds of the lock (0x155C4: each
 * count more there turns the car two or three times as much, to throw it into a slide). A cabinet's heavy wheel seldom gets there, a stick at its edge
 * always does. Measured on the city stage from the car's positions, the wheel held 30..40 frames: past a certain lock the car's path bends no further,
 * only the tail comes out (165 km/h: 22 degrees of turn at 150 counts and at 511, the slide 11 and 31). So a stick or a key goes as far as the lock
 * that still turns the car more, by speed, and further against a slide (the cabinet's motor pulls the wheel that way). A real wheel is never
 * touched, nor are the menus: a coin during the demo drive leaves its last speed standing, so it counts only while the car moves on the map. */
#define LOCK_FULL   0x1FF
#define LOCK_CATCH  340            /* just short of the game's own extra steering, on every stage */
static const struct { int kmh, lock; } lock_at[] = { { 60, LOCK_FULL }, { 80, 330 }, { 100, 230 }, { 125, 190 }, { 165, 150 } };
#define LOCK_N ((int)(sizeof lock_at / sizeof *lock_at))
static double dd_slide;            /* degrees from where the car goes to where it points, + = turned in to the right (dd_slide_frame) */
static int dd_still = 99;         /* frames since the car last moved */
static int dd_steer_help(void);
static int dd_wram16(uint32_t a) { const uint8_t *m = g_ss22.wram + (a - 0xE00000u); return (int16_t)(m[0] << 8 | m[1]); }
static void dd_slide_frame(void)   /* once a frame: the car's place on the map is 0xE02014 / 0xE02018 (long), its heading 0xE02024 (65536 a turn) */
{
    static int32_t lx, lz;
    const int32_t x = (int32_t)rr_read(0xE02014u, 4), z = (int32_t)rr_read(0xE02018u, 4);
    const double dx = (double)x - lx, dz = (double)z - lz, d = dx * dx + dz * dz; lx = x; lz = z;
    dd_still = d > 0 ? 0 : dd_still + (dd_still < 99);
    if (d == 0 && dd_still <= 3) return;                                      /* (a frame without a step, now and then) */
    if (d < 100.0 * 100 || d > 3000.0 * 3000) { dd_slide = 0; return; }          /* (under ~20 km/h; put somewhere else) */
    dd_slide = remainder(dd_wram16(0xE02024u) * 360.0 / 65536 - atan2(dx, -dz) * 57.29578, 360.0);
}
static int dd_stick_lock(int dir)
{
    if (!dd_steer_help()) return LOCK_FULL;
    const int v = dd_still > 3 ? 0 : dd_wram16(0xE01832u) * 100 / 134;                               /* km/h, as the speedometer */
    int lock = v <= lock_at[0].kmh ? LOCK_FULL : lock_at[LOCK_N - 1].lock;
    for (int i = 1; i < LOCK_N; i++)
        if (v > lock_at[i - 1].kmh && v <= lock_at[i].kmh)
            lock = lock_at[i - 1].lock + (lock_at[i].lock - lock_at[i - 1].lock) * (v - lock_at[i - 1].kmh) / (lock_at[i].kmh - lock_at[i - 1].kmh);
    const double against = -dd_slide * dir;                                       /* steering against a slide: up to LOCK_CATCH from 20 degrees on */
    if (against > 5) { const int c = (int)(150 + (LOCK_CATCH - 150) * ((against > 20 ? 20 : against) - 5) / 15); if (c > lock) lock = c; }
    return lock;
}
/* THE SELECT SCREENS WITH A STICK (Esc menu > Dirt Dash > Menu stick; `menu_step` in dd_controls.cfg): the course and car cursors follow the wheel's position,
 * a course every 128 counts and a car every 192 -- a thumbstick crosses all 1022 in a fifth of a second and springs back when let go. So a push is one step,
 * held it goes on twice a second, and let go it stays. 0xE01860 is the screen (4 the courses, 6 the cars; 3..8 from the first to the start), 0xE01869 the
 * course, 0xE0B315 the car (a third of a turn each: 0, 85, 170). Past the wheel's end it goes round the other way: five courses back is the same course.
 * A real wheel is not touched. */
static int dd_menu_step(void);
static int dd_menu_wheel(int dir, int now)
{
    static int prev, held, want, wait, way;
    const int scr = dd_wram16(0xE01860u);
    if (scr < 3 || scr > 8 || !dd_menu_step()) { prev = dir; held = wait = 0; return -1; }
    if (scr != 4 && scr != 6) { prev = dir; held = wait = 0; return now; }
    const int cars = scr == 6, n = cars ? 3 : 5, count = cars ? 192 : 128, cur = cars ? g_ss22.wram[0xB315] / 85 : g_ss22.wram[0x1869];
    if (wait) {                                                              /* a step under way: a little further if the cursor has not followed */
        if (cur == want || --wait == 0) wait = 0;
        else if (wait < 24 && now + way * 8 > 0 && now + way * 8 < 0x3FF) now += way * 8;
    }
    held = dir && dir == prev ? held + 1 : 0;
    const bool step = dir && (dir != prev || (held >= 36 && (held - 36) % 30 == 0));
    prev = dir;
    if (step) {
        want = (cur + dir + n) % n; way = dir; wait = 30;
        now += dir * count;
        if (now < 1 || now > 0x3FE) now -= dir * count * n;
    }
    return now;
}
static const ss22_input_game input = {
    actions, (int)(sizeof actions / sizeof *actions),
    0x001, 0x3FF, 0x1FF, 12,
    { 0x140, 0x100 }, 40,
    { "Enter, then press the new key (Esc cancels)", "Alternates: 6, Enter, Up/Down, A D, Ctrl, Alt", "Pad: stick, RT gas, LT brake, X/Y shift, A" },
    ss22_snd_inputs,
    IN_TEST, IN_SERVICE,
    true,                                   /* the wheel motor: MAME's "J2 pin 7 /TXD ... to a Motor/Feedback PCB", the MCU's UART0 */
    /* the torque sum (0x022E2E-0x022E96, work RAM 0xE00148): the wheel's position x a spring, + a lateral term (0xE00136) and a
     * bump offset (0xE076AC), + the wheel's speed (0xE00144) x a damping, + a surface kick (0xE076AE); per road, a table row of
     * gains (0x022DB4). Clamped to +-0x200, then /8 with a 4-frame dither (0x022F14) into the motor byte. Terms 0 and 2 centre. */
    .torque = { 0xE00148u, 4, 0x5, 0x200 },
    .stick_lock = dd_stick_lock,
    .menu_wheel = dd_menu_wheel,
    .stick_turn = 1,                        /* Stick turn speed: Wheel-like (the cabinet steers with a wheel / handlebar) */
    .test_nav = { "wheel_left", "wheel_right", "gas", NULL },
};

/* widescreen: the race HUD is up while the TIME / POSITION labels are on screen (text cells row 1: col 2 and col 31). Its digits and the map's
 * route are sprites at depth 0..2 (the world's smoke and dust are deeper); the map and the tacho needle are polygons in sub-window viewports. */
static const eng_hud_mark hud_marks[] = { { 1, 2, 0x01CE }, { 1, 31, 0x01C0 } };

static const ss22_press_name presses[] = {
    {"coin", IN_COIN}, {"view", IN_VIEW}, {"service", IN_SERVICE}, {"test", IN_TEST},
    {"up", IN_SHIFTUP}, {"down", IN_SHIFTDN}, {"motion", IN_MOTION} };

/* DD_AUTOPLAY=test: the operator menu (test mode) walked at random -- tools/mame/cov_trace_test.lua, the script MAME's test-mode coverage came from:
 * the cabinet switch on at frame 300 (off for 120 frames every 4000 to restart the menu), then every 12..31 frames a new action held: gas
 * (enter), wheel left/right (choose), shift up/down (change a value), view, service, coin, motion-stop, brake. DD_TEST_SEED picks the walk. */
static void autoplay_test(long n, uint16_t *p, unsigned *wheel, unsigned *gas, unsigned *brake)
{
    static unsigned long long seed; static int init, left; static uint16_t held; static unsigned hw = 512, hg, hb;
    if (!init) { const char *e = getenv("DD_TEST_SEED"); seed = e ? strtoull(e, NULL, 0) : 12345; init = 1; }
    const long t = n - 300;
    if (t >= 0 && !(t >= 4000 && t % 4000 < 120)) *p |= IN_TEST;
    if (n > 400) {
        if (left > 0) left--;
        else {
            unsigned r;
            #define RND(k) (seed = (seed * 1103515245ull + 12345ull) % 2147483648ull, (unsigned)((seed / 65536) % (k)))
            held = 0; hw = 512; hg = 0; hb = 0;
            r = RND(100);
            if      (r < 22) hg = 300;
            else if (r < 40) hw = 512 - 220;
            else if (r < 58) hw = 512 + 220;
            else if (r < 70) held = IN_SHIFTUP;
            else if (r < 80) held = IN_SHIFTDN;
            else if (r < 84) held = IN_VIEW;
            else if (r < 88) held = IN_SERVICE;
            else if (r < 91) held = IN_COIN;
            else if (r < 94) held = IN_MOTION;
            else if (r < 97) hb = 200;
            left = 12 + (int)RND(20);
            #undef RND
        }
    }
    *p |= held; *wheel = hw; *gas = hg; *brake = hb;
}

#define START_DECIDE 620          /* frame the gas pedal first decides (the stage), then again every START_PRESS_EVERY frames (car, transmission) */
#define START_PRESS_EVERY 200
#define START_PRESS_LEN 40
#define START_HOLD 720            /* the wheel stays at the stage's position until here (the cursor follows it: letting go before the stage is decided moves it back) */
#define START_END 900             /* the script is over at this frame (the car is decided, the race is about to start) */
/* --stage NAME: the start of the game played for you. The stage select's cursor follows the wheel's ABSOLUTE position and cycles through the five stages
 * (measured with the wheel held: 100 jungle, 300 mountain, 420 snow, 512 city, 620 hill, then it repeats), and the stage is decided with the gas pedal
 * (the panel says SELECT wheel, DECIDE gas), the car and the transmission the same way. So: two coins, the wheel centred until the select screen is up,
 * held at the stage's position, then the gas pedal to decide -- and the cabinet is the player's again. */
static const struct { const char *name; unsigned wheel; } stages[] = { {"city", 512}, {"jungle", 100}, {"hill", 620}, {"mountain", 300}, {"snow", 420} };
static bool start(const char *name, long n, uint16_t *p, unsigned *wheel, unsigned *gas, unsigned *brake)
{
    (void)brake;
    int st = -1;
    for (int i = 0; i < 5; i++) if (!strcasecmp(name, stages[i].name)) st = i;
    if (st < 0) return false;
    if (n < 0) return true;                                                  /* the name is good */
    if (n >= START_END) return false;
    if ((n >= 300 && n < 306) || (n >= 340 && n < 346)) *p |= IN_COIN;      /* two coins: a game costs two credits */
    *wheel = n < 400 ? 512u : n < START_HOLD ? stages[st].wheel : 512u;
    if (n >= START_DECIDE && (n - START_DECIDE) % START_PRESS_EVERY < START_PRESS_LEN) *gas = 320;
    return true;
}

/* tools/mame/cov_trace_play.lua, frame for frame */
static void autoplay(long n, uint16_t *p, unsigned *wheel, unsigned *gas, unsigned *brake)
{
    const long m = n % 3600;
    const uint16_t keep = *p;                                                /* the --press bits, which arrive in *p */
    static int test = -1;
    if (test < 0) { const char *e = getenv("DD_AUTOPLAY"); test = e && !strcmp(e, "test"); }
    if (test) { autoplay_test(n, p, wheel, gas, brake); return; }
    if ((m >= 300 && m < 306) || (m >= 340 && m < 346)) *p |= IN_COIN;      /* two coins: a game costs two credits */
    if (n >= 500 && n % 120 < 6) *p |= IN_VIEW;                              /* confirms the stage and the car */
    if (n > 1500) *gas = 320;
    *wheel = (unsigned)(512 + (((n / 60) % 2 == 0) ? -180 : 180));
    /* DD_DRIVE=<a>[:<b>]: a fixed test drive instead of the weaving script -- gas full from frame 1300, the wheel at 512+a until frame 2100 and 512+b after
     * (b defaults to a). For comparing how a stage handles, and for MAME to be given the same inputs. */
    static long da = -99999, db;
    if (da == -99999) { const char *e = getenv("DD_DRIVE"); da = 0; db = 0; if (e) { char *q; da = strtol(e, &q, 10); db = *q == ':' ? strtol(q + 1, NULL, 10) : da; } else da = -99999 - 1; }
    /* DD_FOLLOW=<car 0..5>: drive the course along the path that computer car took (the cars: 0xE02814 + 0x100 each, laid out as the player's) */
    { static int fol = -2; static int32_t (*tr)[2]; static int nt, at; static double w;
      if (fol == -2) { const char *e = getenv("DD_FOLLOW"); fol = e ? atoi(e) : -1; if (fol >= 0) tr = malloc(sizeof *tr * 60000); }
      if (fol >= 0 && tr && n >= 1200) {
          const uint32_t c = 0xE02814u + 0x100u * (uint32_t)fol;
          const int32_t cx = (int32_t)rr_read(c, 4), cz = (int32_t)rr_read(c + 4, 4), x = (int32_t)rr_read(0xE02014u, 4), z = (int32_t)rr_read(0xE02018u, 4);
          if (nt < 60000 && (!nt || hypot((double)cx - tr[nt - 1][0], (double)cz - tr[nt - 1][1]) > 200)) { tr[nt][0] = cx; tr[nt][1] = cz; nt++; }
          const double v = dd_wram16(0xE01832u), near_ = 9000 + v * 90;                   /* (1345 units are a metre) */
          while (at + 1 < nt && hypot((double)tr[at][0] - x, (double)tr[at][1] - z) < near_) at++;
          double err = remainder(atan2((double)tr[at][0] - x, -((double)tr[at][1] - z)) * 57.29578 - dd_wram16(0xE02024u) * 360.0 / 65536, 360.0);
          const double lim = dd_stick_lock(err < 0 ? -1 : 1); double to = err * 14; to = to > lim ? lim : to < -lim ? -lim : to;
          w += to > w + 42 ? 42 : to < w - 42 ? -42 : to - w;
          *p = keep; *wheel = (unsigned)(512 + (int)w); *gas = fabs(err) > 25 && v > 90 ? 0u : 320u; *brake = fabs(err) > 35 && v > 110 ? 256u : 0u;
          if (n % 300 == 0) fprintf(stderr, "[FOLLOW] f%ld speed %.0f at %d of %d, error %.0f\n", n, v, at, nt, err);
          return;
      } }
    if (da != -99999 - 1) {
        if (n >= 900) *p = keep;                                         /* no View pulses in the race: the camera stays put (only the --press ones stay) */
        *wheel = (unsigned)(512 + (n < 2100 ? da : db));
        /* DD_FLICK=<from>:<lock>:<frames>[:<frames>]: a stick pushed over to that lock (999 = its edge, with Steering help) and let go, or then
         * pushed the other way, at the Wheel-like pace */
        { static long ff = -1, fl, fh, fc; if (ff < 0) { const char *e = getenv("DD_FLICK"); ff = 0; if (e) sscanf(e, "%ld:%ld:%ld:%ld", &ff, &fl, &fh, &fc); }
          if (ff) { static long at; long to = n >= ff && n < ff + fh ? fl : n >= ff + fh && n < ff + fh + fc ? -fl : 0; if (to == 999 || to == -999) to = (to < 0 ? -1 : 1) * dd_stick_lock(to < 0 ? -1 : 1); at += to > at + 42 ? 42 : to < at - 42 ? -42 : to - at; *wheel = (unsigned)(512 + at); } }
        *gas = n >= 1300 ? 320u : 0u;
        *brake = 0;
        return;
    }
    if (n > 2000 && n % 400 < 40) *brake = 256;
    if (n > 1800 && n % 170 < 5) *p |= IN_SHIFTUP;
    if (n > 1800 && n % 230 < 5) *p |= IN_SHIFTDN;
    if (n > 2200 && n % 900 < 30) *p |= IN_MOTION;
}

/* NO TIME LIMIT (Esc menu > Dirt Dash > Time limit; `no_timer` in dd_controls.cfg; DD_NOTIMER=1 for a headless run): race a course without the
 * clock running out. The race timer is a 16-bit count of FRAMES left, kept in three copies that fall together by one a frame (work RAM
 * 0xE01C02, 0xE02048, 0xE0A808 -- found by dumping work RAM every 10 frames of a race: 2086 at frame 2400 = 34.8 s, the HUD's TIME 33 at
 * frame 2500). Each frame a copy that fell by exactly ONE since the last frame is put back; anything else -- a new stage's or a checkpoint's
 * time, a reset -- goes through, so the timer still shows the stage's time and checkpoints still add to it. Off by default (the arcade);
 * a headless run never reads the cfg, so every gate is unchanged. */
#include "eng_ui.h"
#include "eng_cfg.h"
#include "../../engine/eng_practice.h"
static const uint32_t timer_at[] = { 0x1C02, 0x2048, 0xA808 };
static int no_timer = -1;
static int dd_no_timer(void)
{
    if (no_timer < 0) { const char *e = getenv("DD_NOTIMER"); no_timer = eng_practice_on() || e ? eng_practice_on() || atoi(e) != 0 : eng_cfg_int("no_timer", 0) != 0; }
    return no_timer;
}
static void dd_frame(long n)
{
    (void)n;
    dd_slide_frame();
    /* the game's own signals: a wall's push, another car's (its wheel-kick routine 0x10834 / 0x1087C); 0xE07804 = the springs: -1 off the ground, 1 squashed */
    /* "in a race" = the wheel motor worked in the last five seconds: it rests on a straight, and the run-up to a jump is one (the big jumps gave nothing) */
    static int rest = 300; rest = ss22_input_motor_live() ? 0 : rest < 300 ? rest + 1 : 300;
    { static int lg = -1; if (lg < 0) lg = getenv("DD_AIRLOG") != NULL; if (lg && dd_wram16(0xE07804u) < 0) fprintf(stderr, "[AIR] f%ld motor at rest %d\n", n, rest); }   /* tests */
    eng_crash_signals(rest < 300, dd_wram16(0xE01832u), dd_wram16(0xE07790u), dd_wram16(0xE07E20u), dd_wram16(0xE07804u) < 0);
    { static int lg = -1; if (lg < 0) lg = getenv("DD_STEERLOG") != NULL;       /* DD_STEERLOG=1 (tests) */
      if (lg && n % 10 == 0) fprintf(stderr, "[STEER] f%ld speed word %d still %d slide %.0f lock %d %d\n", n, dd_wram16(0xE01832u), dd_still, dd_slide, dd_stick_lock(-1), dd_stick_lock(1)); }
    { static int lg = -1, was; const int now = dd_wram16(0xE01860u) << 16 | g_ss22.wram[0x1869] << 8 | g_ss22.wram[0xB315]; if (lg < 0) lg = getenv("DD_MENULOG") != NULL;       /* DD_MENULOG=1 (tests) */
      if (lg && now != was) fprintf(stderr, "[MENU] f%ld screen %d course %d car %d wheel %d\n", n, now >> 16, now >> 8 & 255, (now & 255) / 85, dd_wram16(0xE000C0u));
      was = now; }
    static uint16_t last[3]; static int have;
    if (!dd_no_timer()) { have = 0; return; }
    for (int i = 0; i < 3; i++) {
        uint8_t *m = g_ss22.wram + timer_at[i];
        const uint16_t v = (uint16_t)(m[0] << 8 | m[1]);
        if (have && v + 1 == last[i]) { m[0] = (uint8_t)(last[i] >> 8); m[1] = (uint8_t)last[i]; }
        else last[i] = v;
    }
    have = 1;
}
static int steer_help = -1;
static int dd_steer_help(void)
{
    if (steer_help < 0) { const char *e = getenv("DD_STEERHELP"); steer_help = e ? atoi(e) != 0 : eng_cfg_int("steer_help", 1) != 0; }
    return steer_help;
}
static int menu_step = -1;
static int dd_menu_step(void)
{
    if (menu_step < 0) { const char *e = getenv("DD_MENUSTEP"); menu_step = e ? atoi(e) != 0 : eng_cfg_int("menu_step", 1) != 0; }
    return menu_step;
}
static int  pg_rows(void) { return 3; }
static void pg_text(int r, char *l, size_t ln, char *v, size_t vn)
{
    if (r == 1) { snprintf(l, ln, "Steering help"); snprintf(v, vn, "%s", dd_steer_help() ? "ON (stick and keys)" : "OFF (full lock at any speed)"); return; }
    if (r == 2) { snprintf(l, ln, "Menu stick"); snprintf(v, vn, "%s", dd_menu_step() ? "ONE STEP A PUSH" : "AS THE WHEEL (arcade)"); return; }
    snprintf(l, ln, "Time limit");
    snprintf(v, vn, "%s", dd_no_timer() ? "OFF (race with no clock)" : "ON (as the arcade)");
}
static void pg_change(int r, int dir) { (void)dir; if (r == 2) { menu_step = !dd_menu_step(); eng_cfg_set_int("menu_step", menu_step); return; } if (r == 1) { steer_help = !dd_steer_help(); eng_cfg_set_int("steer_help", steer_help); return; } no_timer = !dd_no_timer(); eng_cfg_set_int("no_timer", no_timer); }
static void pg_notes(void (*line)(const char *, ...))
{
    line("OFF: the TIME counter stops falling, so a race never");
    line("ends on time -- drive a course as long as you like.");
    line("Checkpoints and new stages still set the time.");
    line("Steering help: at speed a stick turns the wheel only as far");
    line("as the tyres hold. A real steering wheel is not changed.");
    line("Menu stick: a push moves the course or car by one.");
}
static const eng_ui_page dd_page = { NULL, 380, 196, 0, pg_rows, NULL, NULL, pg_text, pg_change, pg_notes };
static const eng_ui_page *dd_menu_page(void) { return &dd_page; }

/* The dust, mud and spray puffs of the 2D sprite layer, by the first tile of each sprite (found by listing every sprite of whole races on all five stages,
 * against the sprite ROM's pictures): 587..615 are the hill and mountain stages' dust, 635..663 the snow's spray, 743..755 the jungle's mud puffs; the ROM keeps that
 * family in 584..774, and from 775 on the tiles are the HUD (gauges, digits, banners). The Display menu's "Effects" option smooths exactly these.
 * 1788..2079: the glow of the headlights that come on when a car is chosen on the SELECT YOUR CAR screen (the text, the wheel and the AT / MT letters before and
 * after them are not in it). */
static const int fx_tiles[][2] = { { 584, 774 }, { 1788, 2079 } };
/* The headlight glow is drawn 1:1 (not stretched), so smoothing alone cannot touch the ragged edge of its bitmap: these also get a light blur. */
static const int soft_tiles[][2] = { { 1788, 2079 } };

#include "dd_romfix.h"
/* RECOMP ACHIEVEMENTS (found 2026-12-30; docs/achievements-checklist.md): 0xE0AC00 is 1 while a race runs (0 in the demo); then 0xE0895A is 1 over
 * the finish line and 0xE0A82A is 1 at the finish and when the time ran out; 0xE0A910 the position on the screen; 0xE01832 the speed (x 100 / 134 = km/h) */
#include "eng_achieve.h"
static void dd_achieve(void)
{
    const bool on = rr_read(0xE0AC00, 2) == 1;
    eng_ach_race(on ? ENG_ACH_RACING : rr_read(0xE0895A, 2) == 1 ? ENG_ACH_FINISHED : rr_read(0xE0A82A, 2) == 1 ? ENG_ACH_OVER : ENG_ACH_NONE, (int)rr_read(0xE0A910, 2), "Racing");
    eng_ach_speed(on ? (int)rr_read(0xE01832, 2) * 100 / 134 : 0, 200, "speed_200");
}
static const ss22_game game = {
    .ach_id = "dirtdash", .achieve = dd_achieve,
    .name = "Dirt Dash", .tag = "DD", .lname = "dd", .logname = "dirtdash.log", .zip = "dirtdash.zip",
    .out_gain = 2.4,      /* the chip runs ~2.5x hotter than Rave Racer's (raw median RMS 1393 against 563): x6 pinned a race against the limiter; 2.4 lands on Rave Racer's level (~3400 RMS) */
    .more_zips = (const char *const[]){ "dirtdasha.zip", NULL },      /* a split MAME set keeps the World DT2 Ver.A program chips in the clone's own zip */
    .board = &dd_board,
    .dsp = { { {"dt1ptrl0.18k", "dt1ptrl1.16k", "dt1ptrl2.15k"},
               {"dt1ptrm0.18j", "dt1ptrm1.16j", "dt1ptrm2.15j"},
               {"dt1ptru0.18f", "dt1ptru1.16f", "dt1ptru2.15f"} }, 3, dd_c25_exec,     /* the region is three planes of three chips (Prop Cycle's shape) */
               .spin_pc = 0x45BB, .spin_op = 0x2000, .fix_rom = dd_fix_pointrom },   /* the upload routine's LAC *0 / BNEZ poll of polygon-RAM word 0 (~36% of all retired steps) */
    .snd = { "dt1dataa.8k", { "dt1wavea.2l", "dt1waveb.1l" }, { 0, 0x800000 }, 0x1000000, 0xFDFF, { 1, 2 },   /* MAME's c352 region: dt1wavea.2l at 0, dt1waveb.1l at 0x800000 */
             /* MAME's dirtdash(): m_c352->add_route(3, "road", 0.5). The tyres' skid and the road noise play on outputs 2 and 3 alone
              * (the same signal on both; MAME wires only 3) -- without this speaker a drift is silent */
             .aux = { [1] = { "Road speaker", 0.5f } } },
    .video = { { "dt1cg0.8d", "dt1cg1.10d", "dt1cg2.12d", "dt1cg3.13d", "dt1cg4.14d", "dt1cg5.16d", "dt1cg6.18d", "dt1cg7.19d" },
               "dt1ccrl.3d", "dt1ccrh.1d", { "dt1scg0.12f", "dt1scg1.10f" }, 2, 0x1000000, 0xFF,
               true, true,     /* MAME: a 16 MB region, ROMREGION_ERASEFF, the two chips at 0 and 0x200000; the spot is on in its captures */
               .hud = { hud_marks, 2, 0x10, -1 },
               .fx = fx_tiles, .n_fx = 2, .soft = soft_tiles, .n_soft = 1 },
    .input = &input,
    .roms = k_roms, .n_roms = NROMS,
    .entry = L_1074,
    .polls_per_frame = 56000,
    .presses = presses, .n_presses = (int)(sizeof presses / sizeof *presses),
    .autoplay = autoplay,
    .start = start, .start_names = "city, jungle, hill, mountain, snow",
    .pedal_full = { 0x140, 0x100 },
    .link_id_byte = -1,                 /* link play: the cabinet number's EEPROM byte is not known yet */
    .frame = dd_frame,
    .menu_page = dd_menu_page,
};

int main(int argc, char **argv) { return ss22_main(argc, argv, &game); }
