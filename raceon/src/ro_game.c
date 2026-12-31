/* ro_game.c -- RACE ON!'s table for the System 23 host (../s23/include/s23_game.h): MAME's raceon set (World, RO2 Ver. A), Super System 23
 * with the GMEN board, ASCA-5 I/O board -- the same machine as Gunmen Wars (values from MAME's namcos23.cpp namcoss23_gmen_state::raceon,
 * ROM_START(raceon), INPUT_PORTS_START(raceon)). MAME: "Locks up after POST" -- no MAME reference past the self-test.
 * The GMEN board (SH-2 + FireWire link chip, src/ro_gmen.c) is Gunmen Wars' model; Race On!'s link is not done (ro_link_* below: one cabinet). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "s23_game.h"
#include "s23_host.h"

static const eng_rom_t chips[] = {
    { "ro2vera.ic2", 0x200000, NULL, NULL, 0x08B94548 }, { "ro2vera.ic1", 0x200000, NULL, NULL, 0x4270884B },
    { "ro2vera.ic3", 0x80000, NULL, NULL, 0xA763ECB7 },  { "asc5_io-a.ic14", 0x20000, NULL, NULL, 0x5964767F },
    { "ro1mtah.2j", 0x800000, NULL, NULL, 0x216ABFB1 }, { "ro1mtal.2h", 0x800000, NULL, NULL, 0x17646306 },
    { "ro1cgll.4m", 0x800000, NULL, NULL, 0x12C64936 }, { "ro1cglm.4k", 0x800000, NULL, NULL, 0x7E8BB4FC },
    { "ro1cgum.4j", 0x800000, NULL, NULL, 0xB9767735 }, { "ro1cguu.4f", 0x800000, NULL, NULL, 0x8FEF8BD4 },
    { "ro1ccrl.7f", 0x400000, NULL, NULL, 0xFE50E424 }, { "ro1ccrh.7e", 0x200000, NULL, NULL, 0x1C958DE2 },
    { "ro1pt0h.7a", 0x400000, NULL, NULL, 0xB052C0DC }, { "ro1pt0l.7c", 0x400000, NULL, NULL, 0x4F09E946 },
    { "ro1pt1h.5a", 0x400000, NULL, NULL, 0x94C6BE22 }, { "ro1pt1l.5c", 0x400000, NULL, NULL, 0x307B30F2 },
    { "ro1pt2h.4a", 0x400000, NULL, NULL, 0xB77886F2 }, { "ro1pt2l.4c", 0x400000, NULL, NULL, 0x6EAEC66B },
    { "ro1pt3h.3a", 0x400000, NULL, NULL, 0x87B8F7C5 }, { "ro1pt3l.3c", 0x400000, NULL, NULL, 0xEE1A4D1D },
    { "ro1wavel.2c", 0x800000, NULL, NULL, 0xC6ACA840 }, { "ro2waveh.2a", 0x800000, NULL, NULL, 0xCEECBF0D },
};
static const char *const zips[] = { "raceon.zip", "namco_asca5.zip" };

int s23_rom_read(const char *dir, const char *name, uint8_t *dst, size_t n);   /* ../s23/src/s23_rom.c */

/* the boot image (4 MB at 0x1FC00000): .ic2 and .ic1 byte-interleaved, .ic2 first (MAME ROM_LOAD16_BYTE) */
static int rom_boot(const char *dir, uint8_t *boot)
{
    uint8_t *a = malloc(0x200000), *b = malloc(0x200000);
    const int ok = a && b && s23_rom_read(dir, "ro2vera.ic2", a, 0x200000) && s23_rom_read(dir, "ro2vera.ic1", b, 0x200000);
    if (ok) for (uint32_t k = 0; k < 0x200000; k++) { boot[2 * k] = a[k]; boot[2 * k + 1] = b[k]; }
    free(a); free(b);
    return ok;
}
/* the sub-CPU's (H8/3002) program: ro2vera.ic3, word-swapped (MAME ROM_LOAD16_WORD_SWAP) */
static int rom_sub(const char *dir, uint8_t *dst, size_t n)
{
    if (n < 0x80000 || !s23_rom_read(dir, "ro2vera.ic3", dst, 0x80000)) return 0;
    for (uint32_t k = 0; k < 0x80000; k += 2) { const uint8_t t = dst[k]; dst[k] = dst[k + 1]; dst[k + 1] = t; }
    return 1;
}
/* the I/O board's (ASCA-5, H8/3334) program: the first n bytes of asc5_io-a.ic14 */
static int rom_io(const char *dir, uint8_t *dst, size_t n)
{
    uint8_t *all = malloc(0x20000);
    const int ok = all && n <= 0x20000 && s23_rom_read(dir, "asc5_io-a.ic14", all, 0x20000);
    if (ok) memcpy(dst, all, n);
    free(all);
    return ok;
}

/* ---- the GMEN board, main-CPU side (MAME namcoss23_gmen_state::mips_map); the SH-2 behind it: src/ro_gmen.c ---- */
extern uint8_t ro_gmen_ram[0x10000 + 4];
void ro_gmen_reset_release(void), ro_gmen_command_written(void), ro_gmen_run(uint64_t main_now);
uint64_t s23_cycles_now(void);
static uint32_t be_rd(const uint8_t *p, int n) { uint32_t v = 0; for (int i = 0; i < n; i++) v = v << 8 | p[i]; return v; }
static void be_wr(uint8_t *p, int n, uint32_t v) { for (int i = n - 1; i >= 0; i--) { p[i] = (uint8_t)v; v >>= 8; } }
/* ---- THE STR PCB (the steering wheel's force-feedback board; MAME does not emulate it: "locks up after POST", error E20 here without it).
 * The main CPU sees a byte-wide serial port at 0x0E800000 (MAME: the "sub_comm" RS-232) with its OWN interrupt, pin IP6 (Int4): the
 * monitor's dispatcher (boot 0x400) scans Cause from IP7 down through the table at 0x803F0F7C, and the game puts its port handler
 * 0x80000A20 (-> 0x8000E880) in IP6's slot. +0 read = status (bit 0 a byte received, bit 1 ready to send), +0 write = control (bit 0x20
 * = interrupt when ready to send: main 0x8000E99C / 0x8000E9E4; bit 0x10 taken as receive-interrupt enable), +2 = the data byte (read:
 * the next reply byte; write: send one). The game's replies are 3 ASCII bytes (main 0x80018250): "E0n" = self-test result n (E00 =
 * good), "C01" / "C06", "H.."; a reply of E00 to each command passes the self-test. $RO_STRLOG=1 logs the traffic. */
static uint8_t str_rx[64]; static int str_rn, str_rp;          /* the board's replies waiting for the game */
static uint8_t str_cmd[64]; static int str_cn;                 /* the command being received */
/* The command, one a frame (built by main 0x80018BA8, sent by 0x80018AAC): FF FF, the wheel's centre (low byte, then high: 0x200), the spring's strength 0-7F, 0,
 * friction 0-7F, 0, a push -7F..7F, 0. FF FF FF 01 = the start-up one. In a race (main 0x8002BBC0) the spring grows with the cornering, the push is
 * the road (by its surface and the speed) and a crash swings the centre and the push for 10 frames. A positive push is toward the wheel's
 * LOWER side: in a crash it goes with the centre (recorded 2026-12-29) */
static uint8_t str_force[10]; static uint32_t str_force_at;
static uint16_t str_ctl;                                       /* the control register */
static void str_irq(void) { s23_irq_set(S23_SRC_RS232, ((str_ctl & 0x10) && str_rp < str_rn) || (str_ctl & 0x20)); }
static void str_reply(const char *s) { while (*s && str_rn < (int)sizeof str_rx) str_rx[str_rn++] = (uint8_t)*s++; }
static void str_byte(uint8_t b)
{
    static int lg = -1; if (lg < 0) lg = getenv("RO_STRLOG") != NULL;
    if (str_cn < (int)sizeof str_cmd) str_cmd[str_cn++] = b;
    if (str_cn == 10 && str_cmd[0] == 0xFF && str_cmd[1] == 0xFF && str_cmd[2] != 0xFF) { extern uint32_t rr_frame; memcpy(str_force, str_cmd, 10); str_force_at = rr_frame; }
    if (lg) { extern uint32_t rr_frame; fprintf(stderr, "[STR] f%u game sends %02X '%c'\n", rr_frame, b, b >= 32 && b < 127 ? b : '.'); }
}
static int str_read(uint32_t p, int size, uint32_t *v)
{
    (void)size;
    /* a command is 10 bytes (main 0x80018AC0 sends 10) -- ponytail: one answer for every command, until the log shows which need others */
    if (str_cn >= 10 && str_rp >= str_rn) { str_rn = str_rp = 0; str_cn = 0; str_reply("E00"); }
    if (p == 0x0E800000u) { *v = (str_rp < str_rn ? 1u : 0u) | 2u;
        { static int n; extern uint32_t rr_pc, rr_frame; if (getenv("RO_STRLOG") && n++ < 40) fprintf(stderr, "[STR] f%u status %X pc %08X\n", rr_frame, *v, rr_pc); }
        return 1; }
    if (p == 0x0E800002u) { *v = str_rp < str_rn ? str_rx[str_rp++] : 0;
        if (getenv("RO_STRLOG")) { extern uint32_t rr_frame, rr_pc; fprintf(stderr, "[STR] f%u game reads %02X pc %08X\n", rr_frame, *v, rr_pc); }
        str_irq(); return 1; }
    return 0;
}
static void namcam_command(uint32_t cmd), namcam_snapshot(void);   /* the NamCam (below) */
static int ro_read(uint32_t p, int size, uint32_t *v)
{
    if (p == 0x0E704000u) namcam_snapshot();                                           /* the photo's palette read back (main 0x8008281C) */
    if ((p & ~3u) == 0x0E800000u) return str_read(p, size, v);
    if (p >= 0x0E400000u && p < 0x0E800000u) ro_gmen_run(s23_cycles_now());          /* the SH-2 catches up with the main CPU first */
    if (p >= 0x0E700000u && p + (uint32_t)size <= 0x0E710000u) { *v = be_rd(ro_gmen_ram + (p - 0x0E700000u), size);
        /* $RO_SHLOG=from:to (frames): the main CPU's reads of the shared RAM, each address once a frame */
        { static long f0 = -2, f1; if (f0 == -2) { f0 = -1; const char *e = getenv("RO_SHLOG"); if (e) sscanf(e, "%ld:%ld", &f0, &f1); }
          extern uint32_t rr_frame, rr_pc; static uint32_t lastf, seen[64]; static int ns;
          if (f0 >= 0 && (long)rr_frame >= f0 && (long)rr_frame <= f1) { if (rr_frame != lastf) { lastf = rr_frame; ns = 0; }
              int dup = 0; for (int i = 0; i < ns; i++) if (seen[i] == p) dup = 1;
              if (!dup && ns < 64) { seen[ns++] = p; fprintf(stderr, "[SH] f%u main reads +%04X (%d) = %X pc %08X\n", rr_frame, p - 0x0E700000u, size, *v, rr_pc); } } }
        return 1; }
    if (p >= 0x0E400000u && p < 0x0E400004u) { ro_gmen_reset_release(); *v = 0; return 1; }   /* sh2_trigger_r: the SH-2 out of reset */
    if (p >= 0x0E600000u && p < 0x0E600004u) { *v = size == 4 ? 1 : 0; return 1; }          /* mips_sh2_unk_r: 0x00000001 */
    return 0;
}
static int ro_write(uint32_t p, int size, uint32_t v)
{
    if (p == 0x0E800002u) { str_byte((uint8_t)v);
        if (str_cn >= 10 && str_rp >= str_rn) { str_rn = str_rp = 0; str_cn = 0; str_reply("E00"); }   /* (see str_read) */
        str_irq(); return 1; }
    if (p == 0x0E800000u) {                                                            /* the STR port's control */
        if (getenv("RO_STRLOG")) { extern uint32_t rr_frame; fprintf(stderr, "[STR] f%u control %04X\n", rr_frame, v); }
        /* the self-test only LISTENS (main 0x80017E98: no command sent): after the port is set up the board reports its power-up test */
        /* receive on, sending off (main 0x8000E9E4: the port re-armed, e.g. the self-test's start at 0x80017EF4, which then clears its
         * buffers and listens): the board reports. ponytail: answers every re-arm with E00 -- other states need the real board's replies */
        if ((v & 0x30) == 0x10) { str_rn = str_rp = str_cn = 0; str_reply("E00"); }
        str_ctl = (uint16_t)v; str_irq();
        return 1;
    }
    (void)size;
    if (p >= 0x0E700000u && p + (uint32_t)size <= 0x0E710000u) {
        ro_gmen_run(s23_cycles_now());
        be_wr(ro_gmen_ram + (p - 0x0E700000u), size, v);
        { static long f0 = -2, f1; if (f0 == -2) { f0 = -1; const char *e = getenv("RO_SHLOG"); if (e) sscanf(e, "%ld:%ld", &f0, &f1); }
          extern uint32_t rr_frame, rr_pc; static unsigned n;
          if (f0 >= 0 && (long)rr_frame >= f0 && (long)rr_frame <= f1 && (p < 0x0E704000u || p >= 0x0E708000u) && n++ < 3000)
              fprintf(stderr, "[SH] f%u main writes +%04X (%d) = %X pc %08X\n", rr_frame, p - 0x0E700000u, size, v, rr_pc); }
        /* mips_to_sh2_shared_w: a command at +0x20 (the high half written, below 0x0100) interrupts the SH-2 (IRQ6) */
        if (p == 0x0E700020u && (size == 4 ? (v >> 24) == 0 : size == 2 && (v >> 8) == 0)) ro_gmen_command_written();
        if (p == 0x0E700020u && size == 2) namcam_command(v);
        return 1;
    }
    if (p >= 0x0100005Cu && p < 0x01000060u) { s23_irq_set(S23_SRC_C361, 0); return 1; }      /* Super System 23: C361 acknowledge */
    return 0;
}
/* ponytail: no link yet -- the GMEN chip model's link hooks answer "one cabinet" (Gunmen Wars' gw_link.c is the model when it is wanted) */
int ro_link_nodes(void) { return 0; }
int ro_link_node(void) { return 0; }
void ro_link_send(int kind, int dst, const uint32_t *q, int n, uint64_t t) { (void)kind; (void)dst; (void)q; (void)n; (void)t; }
void ro_link_deliver(uint64_t t) { (void)t; }

/* ---- THE CONTROLS (MAME raceon ports): ASCA-5 A/D 0 = the HANDLE, 1 = GAS, 2 = BRAKE (10 bits, centre 0x200); switches: Enter (p1.1),
 * View Change (p1.0), Select Up / Down (p1.5 / p1.4), coin, test. The wheel and pedals come from the shared input code (keys ramp, pads). */
#include <SDL2/SDL.h>
#include "ss22_input.h"
extern uint16_t s23_inputs;
extern uint16_t (*s23_asca_analog)(int ch);
#define RO_IN_COIN    0x0001
#define RO_IN_SERVICE 0x0004
#define RO_IN_TEST    0x0008
#define RO_IN_VIEW    0x0010
#define RO_IN_ENTER   0x0020
#define RO_IN_UP      0x0040
#define RO_IN_DOWN    0x0080
static uint8_t ro_asca_in(int n, int test_on)
{
    const uint16_t in = s23_inputs;
    switch (n) {   /* MAME namco_asca_1_device::in_r: 0x6000 = ~(p1.0 << 4 | p1.1 << 3 | p1.4 << 2 | p1.5 << 1 | test) */
    case 0: return (uint8_t)~((!!(in & RO_IN_VIEW)) << 4 | (!!(in & RO_IN_ENTER)) << 3 | (!!(in & RO_IN_DOWN)) << 2 | (!!(in & RO_IN_UP)) << 1 | test_on);
    case 1: return 0xFF;
    case 2: return (uint8_t)~((!!(in & RO_IN_COIN)) << 3);
    default: return (uint8_t)~0x03;                 /* both coin counters connected */
    }
}
static unsigned wheel = 0x200, gas, brake;
static uint16_t ro_analog(int ch)
{
    /* MAME: Gas and Brake are PORT_REVERSE -- released reads HIGH, pressed LOW. $RO_PEDALS=normal flips them (calibration knob until the
     * test menu's I/O page confirms the direction) */
    static int flip = -1; if (flip < 0) { const char *e = getenv("RO_PEDALS"); flip = e && !strcmp(e, "normal"); }
    { extern int s23_rec_analog_replay; extern uint16_t s23_analog_in[8];   /* a replay drives from the recording (s23_main.c session_rec) */
      if (s23_rec_analog_replay) { wheel = s23_analog_in[0]; gas = s23_analog_in[1]; brake = s23_analog_in[2]; }
      { static int dbg = -1; if (dbg < 0) dbg = getenv("RO_ANDBG") != NULL; extern uint32_t rr_frame; static uint32_t lf; if (dbg && rr_frame != lf && rr_frame % 100 == 0) { lf = rr_frame; fprintf(stderr, "[AN] f%u rep %d in %04X %04X %04X wheel %X gas %X\n", rr_frame, s23_rec_analog_replay, s23_analog_in[0], s23_analog_in[1], s23_analog_in[2], wheel, gas); } } }
    const unsigned g = flip ? gas : 0x3FF - gas, b = flip ? brake : 0x3FF - brake;
    { static long a = -2, z; static unsigned v; if (a == -2) { a = -1; const char *e = getenv("RO_WHEEL"); if (e) sscanf(e, "%ld:%ld:%x", &a, &z, &v); }   /* TEST: $RO_WHEEL=from:to:hexvalue */
      extern uint32_t rr_frame; if (ch == 0 && a >= 0 && (long)rr_frame >= a && (long)rr_frame <= z) return (uint16_t)v; }
    { static long a = -2, z; static unsigned v; if (a == -2) { a = -1; const char *e = getenv("RO_GAS"); if (e) sscanf(e, "%ld:%ld:%x", &a, &z, &v); }   /* TEST: $RO_GAS=from:to:hex pressed amount (0-3FF) */
      extern uint32_t rr_frame; if (ch == 1 && a >= 0 && (long)rr_frame >= a && (long)rr_frame <= z) return (uint16_t)(flip ? v : 0x3FF - v); }
    switch (ch) { case 0: return (uint16_t)wheel; case 1: return (uint16_t)g; case 2: return (uint16_t)b; default: return 0x200; }
}
__attribute__((constructor)) static void ro_controls_init(void) { s23_asca_analog = ro_analog; }
static const ss22_action ro_actions[] = {
    { "Insert coin",     "coin",     SDL_SCANCODE_5,      SDL_SCANCODE_6,       RO_IN_COIN,  0, SS22_PAD(SDL_CONTROLLER_BUTTON_BACK) },
    { "Enter / Start",   "enter",    SDL_SCANCODE_1,      SDL_SCANCODE_RETURN,  RO_IN_ENTER, 0, SS22_PAD(SDL_CONTROLLER_BUTTON_START) | SS22_PAD(SDL_CONTROLLER_BUTTON_A) },
    { "View change",     "view",     SDL_SCANCODE_V,      SDL_SCANCODE_UNKNOWN, RO_IN_VIEW,  0, SS22_PAD(SDL_CONTROLLER_BUTTON_Y) },
    { "Steer left",      "left",     SDL_SCANCODE_LEFT,   SDL_SCANCODE_A,       0, SS22_AX_WHEEL_LEFT,  0 },
    { "Steer right",     "right",    SDL_SCANCODE_RIGHT,  SDL_SCANCODE_D,       0, SS22_AX_WHEEL_RIGHT, 0 },
    { "Gas",             "gas",      SDL_SCANCODE_UP,     SDL_SCANCODE_W,       0, SS22_AX_PEDAL1, 0 },
    { "Brake",           "brake",    SDL_SCANCODE_DOWN,   SDL_SCANCODE_S,       0, SS22_AX_PEDAL2, 0 },
    { "Select up",       "sel_up",   SDL_SCANCODE_PAGEUP,   SDL_SCANCODE_UNKNOWN, RO_IN_UP,   0, SS22_PAD(SDL_CONTROLLER_BUTTON_DPAD_UP) },
    { "Select down",     "sel_down", SDL_SCANCODE_PAGEDOWN, SDL_SCANCODE_UNKNOWN, RO_IN_DOWN, 0, SS22_PAD(SDL_CONTROLLER_BUTTON_DPAD_DOWN) },
    { "Service",         "service",  SDL_SCANCODE_9,      SDL_SCANCODE_UNKNOWN, RO_IN_SERVICE, 0, 0 },
    { "Test",            "test",     SDL_SCANCODE_F2,     SDL_SCANCODE_UNKNOWN, RO_IN_TEST,    0, 0 },
    { "Test menu choose", "op_enter", SDL_SCANCODE_HOME, SDL_SCANCODE_UNKNOWN, RO_IN_ENTER, 0, 0 },
};
static void ro_send_inputs(uint16_t pressed, unsigned w, unsigned p1, unsigned p2)
{
    static int scripted = -1; if (scripted < 0) scripted = getenv("S23_PRESS") != NULL || getenv("S23_REPLAY") != NULL;
    extern uint16_t s23_analog_in[8]; extern int s23_rec_analog_replay;
    if (!s23_rec_analog_replay) { s23_analog_in[0] = (uint16_t)w; s23_analog_in[1] = (uint16_t)p1; s23_analog_in[2] = (uint16_t)p2; }   /* the session recording's
                                                   * "A" columns (s23_game.rec_analog): wheel, gas, brake -- before, only the buttons were recorded and a replay never drove */
    wheel = w; gas = p1; brake = p2;
    if (!scripted) s23_inputs = pressed;
}
/* ponytail: the spring gives its full strength at a quarter of the wheel's travel (128) -- the real board's slope is not known; Controls > FFB centering tunes it.
 * The friction is left to the wheel itself */
static void ro_motor(void)
{
    extern uint32_t rr_frame; double spring = 0, push = 0; bool crash = false;
    if (str_force_at && rr_frame - str_force_at <= 3) {                /* (nothing sent for a while: no force) */
        const int c = str_force[3] << 8 | str_force[2]; double off = ((int)ro_analog(0) - c) / 128.0;
        if (off > 1) off = 1;
        if (off < -1) off = -1;
        spring = off * str_force[4] / 127.0; push = (int8_t)str_force[8] / 127.0; crash = c != 0x200;
    }
    static int lg = -1; if (lg < 0) lg = getenv("RO_FFBLOG") != NULL;
    if (lg && str_force_at) fprintf(stderr, "[ROFFB] f%u spring %+.2f push %+.2f%s\n", rr_frame, spring, push, crash ? " CRASH" : "");
    ss22_input_motor_parts(spring, crash ? 0 : push, crash ? push : 0);
}
static const ss22_input_game ro_input = {
    .wheel_motor = true, .motor = ro_motor,
    .actions = ro_actions, .n = (int)(sizeof ro_actions / sizeof *ro_actions),
    .wheel_min = 0x001, .wheel_max = 0x3FF, .wheel_key_span = 0x1FF, .wheel_step = 12,
    .pedal_max = { 0x3FF, 0x3FF }, .pedal_step = 24,
    .notes = { "Enter, then press the new key (Esc cancels)",
               "Pad: left stick steers, RT gas, LT brake, A / Start enter, Y view, Back coin", NULL },
    .send = ro_send_inputs, .test_bit = RO_IN_TEST, .service_bit = RO_IN_SERVICE,
    .stick_turn = 1,                        /* Stick turn speed: Wheel-like (the cabinet steers with a wheel / handlebar) */
};

/* ---- THE NAMCAM (the user: the game photographs the player for use in the race). On the cabinet the GMEN board's camera fills the photo
 * texture page 0x1F000 (palette 0x7E; main 0x800827C8 copies that palette's 256 colours from shared +0x4000) -- here the photo page is
 * ours (s23_game.photo_page): a WEBCAM (src/ro_cam.c) or a PHOTO FILE beside the .exe, grey without either. The camera step, measured
 * (coin, course, car): main sets the camera up with commands 0x27-0x2B at shared +0x20 ("YOUR PICTURE IS BEING TAKEN"), counts 4..1
 * ("FIT YOUR FACE WITHIN THE FRAME", the brake takes it early), then reads the picture's palette back = THE SNAPSHOT (frame 3417 of
 * the test run). So: the webcam starts at command 0x2B, the photo is its picture at the first +0x4000 read after that, every 128-wide
 * slot of the page gets it (ponytail: one cabinet; linked cabinets would each need their own slot, as Gunmen Wars'). Options page
 * "NamCam photo": Auto (photo file, else webcam, else grey) / Webcam / Photo file / Off. */
#include "eng_cfg.h"
#include "eng_ui.h"
void ro_cam_start(void), ro_cam_stop(void); int ro_cam_frame(uint32_t *dst), ro_cam_failed(void), ro_image_load(const char *path, uint32_t *dst);
static int namcam_src = -1;
#define RO_PIC_W 256                                             /* the webcam's / photo file's picture: 4:3 (src/ro_cam.c) */
#define RO_PIC_H 192
static uint32_t photo_file[RO_PIC_W * RO_PIC_H]; static int have_file, file_tried; static char photo_name[32];
static int src_now(void) { if (namcam_src < 0) namcam_src = eng_cfg_int("namcam_source", 0) & 3; return namcam_src; }
static void photo_load(void)
{
    if (file_tried) return; file_tried = 1;
    static const char *names[] = { "photo.jpg", "photo.jpeg", "photo.png", "photo.bmp", "photo.webp", "photo.gif" };
    for (unsigned k = 0; k < sizeof names / sizeof *names; k++) {
        FILE *t = fopen(names[k], "rb"); if (!t) continue; fclose(t);
        if (ro_image_load(names[k], photo_file)) { have_file = 1; snprintf(photo_name, sizeof photo_name, "%s", names[k]); fprintf(stderr, "[NAMCAM] %s loaded as the player's photo\n", names[k]); return; }
        snprintf(photo_name, sizeof photo_name, "%s (unreadable)", names[k]);
    }
}
static int use_file(void) { photo_load(); const int s = src_now(); return have_file && (s == 0 || s == 2); }
static int use_cam(void) { photo_load(); const int s = src_now(); return s == 1 || (s == 0 && !have_file); }
/* THE PAGE'S SHAPES (measured, $S23_POLYDUMP corners): the camera screen's square and the race's photo box read u 384-511, v 0-127; the
 * attract LIVE! screen reads u 0-207, v 0-77 stretched over 640 x 320 (a 2:1 picture). The countdown and LIVE! map u left-to-right, the
 * race box right-to-left: the camera board keeps the picture MIRRORED (a mirror to the player; the race shows him as others see him) --
 * so the picture goes in mirrored. fit(): the centre of a RO_PIC picture at the screen aspect, mirrored, into a w x h area of the page */
static void fit(const uint32_t *img, uint32_t *dst, int stride, int w, int h, float aspect)
{
    int cw = RO_PIC_W, ch = (int)(RO_PIC_W / aspect); if (ch > RO_PIC_H) { ch = RO_PIC_H; cw = (int)(RO_PIC_H * aspect); }
    const int ox = (RO_PIC_W - cw) / 2, oy = (RO_PIC_H - ch) / 2;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++)
        dst[y * stride + x] = img ? img[(oy + y * ch / h) * RO_PIC_W + ox + (w - 1 - x) * cw / w] : 0x808080;
}
static void photo_set(const uint32_t *img)                       /* every 128-wide slot of the page (NULL = grey) */
{
    for (int s = 0; s < S23_PHOTO_W / 128; s++) fit(img, s23_photo_tex + s * 128, S23_PHOTO_W, 128, 128, 1.f);
    s23_photo_gen++;
}
static void live_set(const uint32_t *img) { fit(img, s23_photo_tex, S23_PHOTO_W, 208, 80, 208.f / 80 * 2.f / (208.f / 78)); s23_photo_gen++; }   /* the LIVE! picture (+2 rows: the filter's edge) */
static int cam_armed;                                            /* the camera step began (command 0x2B); the snapshot not yet taken */
static uint32_t cam_from;                                        /* the frame it began: the attract LIVE! demo never takes a snapshot */
static uint32_t cam_last05;                                      /* the last command 05: the game sends it every frame while the camera runs;
                                                                  * 20 frames without it = the step is over (the LIVE! demo: f3538-~4240) */
#define RO_CAM_MAX 900                                           /* and a step ends by itself after this many frames at most */
static void namcam_command(uint32_t cmd)
{
    if (cmd == 0x05) { extern uint32_t rr_frame; cam_last05 = rr_frame; return; }   /* every frame of a camera step (measured; game and attract) */
    if (cmd != 0x2B) return;
    { extern uint32_t rr_frame; cam_from = rr_frame; }
    cam_armed = 1; photo_set(use_file() ? photo_file : NULL); live_set(use_file() ? photo_file : NULL);
    if (use_cam()) ro_cam_start();
    { extern uint32_t rr_frame; fprintf(stderr, "[NAMCAM] f%u camera step: %s\n", rr_frame, use_file() ? "photo file" : use_cam() ? "webcam" : "off (grey)"); }
}
static void namcam_snapshot(void)
{
    if (!cam_armed) return; cam_armed = 0;
    static uint32_t live[RO_PIC_W * RO_PIC_H];
    if (!use_file() && use_cam() && ro_cam_frame(live)) photo_set(live);
    ro_cam_stop();
    { extern uint32_t rr_frame; fprintf(stderr, "[NAMCAM] f%u snapshot\n", rr_frame); }
}
/* THE LIVE PREVIEW (measured, 30-frame shots through the countdown): "FIT YOUR FACE WITHIN THE FRAME" 5..2 has NO 3D at all -- on the
 * cabinet the camera board's own video shows there -- and at "1" the game draws the photo square itself (texture page 0x1F000, x 189-450,
 * y 5-265 of 640 x 480) until the white flash = the snapshot. So, through the camera step: the photo page gets the webcam's latest
 * picture every frame (the game's own square at "1"), and while a frame has no 3D our overlay shows it in the same square (5..2). The
 * "YOUR PICTURE IS BEING TAKEN" screen before it has 3D: left alone. $RO_PREVIEW=0 turns the overlay off. */
#include "../../s23/src/s23_c435.h"
/* THE SPACE BACKDROP (Theme Park's space section; the user: "the namco spaceship just appears, and the same for the planet"): model 0x1D1B
 * is a starfield close to the camera (depth 400-14000) pushed back by its polygons' z bias 0x1FBD0 -- x1 that sorted it at ~160000,
 * IN FRONT of the shuttle (model 0x0DB7, 165000-190000), which showed only once nearer than the stars. x16 = 0x1FBD00, just inside the
 * deepest key: plainly meant as "behind everything". (ponytail: this model only; another backdrop with the same trick needs adding) */
static int ro_zbias_scale(int model) { return model == 0x1D1B ? 16 : 1; }
/* WIDESCREEN: the menus' brick wall is one tile (model 6129) in rows; the two shifted rows (x +-2391..2400) stop at the 4:3 picture's edge and left
 * black boxes at the sides: one more tile outside each */
static void ro_wall(s23_render_list *l)
{
    int s23_gl_wide(void); if (s23_gl_wide() <= 0) return;
    for (int i = 0, n = l->count; i < n && l->count < S23_RENDER_MAX; i++) {
        const s23_render_entry *e = &l->e[i]; const int x = e->v[0] < 0 ? -e->v[0] : e->v[0];
        if (e->type != S23_RE_MODEL || e->model != 6129 || x < 2300 || x > 2500) continue;
        l->e[l->count] = *e; l->e[l->count++].v[0] *= 3;
    }
}
static void ro_list_hook(void *list)
{
    s23_render_list *l = list;
    ro_wall(l);
    static uint32_t live[RO_PIC_W * RO_PIC_H]; static int have_live;
    extern uint32_t rr_frame;
    if (cam_armed && (rr_frame - cam_from > RO_CAM_MAX || (rr_frame - cam_from > 20 && rr_frame - cam_last05 > 20))) { cam_armed = 0; ro_cam_stop(); fprintf(stderr, "[NAMCAM] f%u camera step over (no snapshot: the attract demo)\n", rr_frame); }
    static s23_render_list held; static uint32_t held_at;
    if (!cam_armed) { have_live = 0; held_at = 0; return; }
    /* THE ATTRACT'S LIVE! PICTURE FLASHED (a tester's report; measured f3540-4104): the game sends its 3D only every 4th frame there (it waits for the
     * camera), the board keeps showing the last picture -- ours went black, or to the countdown's square below, 15 times a second. So a camera
     * step's frame with no 3D keeps the last list, up to 8 frames; the countdown has none for seconds and gets its preview as before */
    if (l->count) { held = *l; held_at = rr_frame; }
    else if (held_at && rr_frame - held_at <= 8) *l = held;
    if (!use_file() && use_cam() && ro_cam_frame(live)) { have_live = 1; photo_set(live); live_set(live);
        { static const char *d; static int init; if (!init) { init = 1; d = getenv("RO_CAMDUMP"); }   /* $RO_CAMDUMP=file.ppm: the webcam's picture, once a second */
          if (d && rr_frame % 60 == 0) { FILE *f = fopen(d, "wb"); if (f) { fprintf(f, "P6 %d %d 255\n", RO_PIC_W, RO_PIC_H);
              for (int i = 0; i < RO_PIC_W * RO_PIC_H; i++) { fputc(live[i] >> 16 & 255, f); fputc(live[i] >> 8 & 255, f); fputc(live[i] & 255, f); } fclose(f); } } } }
    static int off = -1; if (off < 0) { const char *e = getenv("RO_PREVIEW"); off = e && *e == '0'; }
    const uint32_t *pic = use_file() ? photo_file : have_live ? live : NULL;
    if (off || l->count || !pic) return;
    l->img_on = 1; l->img_x0 = 189; l->img_x1 = 451; l->img_y0 = 5; l->img_y1 = 266; fit(pic, l->img, 128, 128, 128, 1.f);
}
/* ---- DRAW DISTANCE (Options; a deliberate change, "arcade" = the lifted function untouched) -----------------------------------------
 * Every frame FUN_8005104c walks the course's blocks: a block is drawn if it lies inside the view's four planes (FUN_80050e30), in one of
 * three detail versions by its distance. FUN_8004fca8 (from FUN_8005166c) sets the view up from a small record: a0 = its height to its
 * width (12288 / 16384), a1 = the angle across (65536 = a turn), a2 = how far, a3 and a fifth argument on the stack = the distances where the detail drops. The race's record
 * (0x8033C8D0) says 74.5 degrees and 70400: the 4:3 picture's own, so in widescreen blocks came on inside the picture's sides, and at any
 * width far ones in plain sight (the user: "scenery pop in the far distance on widescreen"). Here the angle follows the picture and the
 * distances the option; the detail distances are divided by the angle in there, so they are scaled back up with it. The mirror has a
 * record of its own (0x8033C830), left alone. The road list holds 256 blocks (the arcade's race uses 4 to 6). */
#include "lift_rt.h"
#include <math.h>
#define RO_VIEW_RACE 0x8033C8D0u
void L_8004FCA8_at(uint32_t pc);
static int ro_draw = -1;                                      /* 0 = arcade, 1 = far, 2 = farthest */
static int ro_draw_now(void)
{
    if (ro_draw < 0) { const char *e = getenv("RO_DRAW"); ro_draw = e ? atoi(e) : eng_cfg_int("draw_distance", 2); if (ro_draw < 0 || ro_draw > 2) ro_draw = 2; }
    return ro_draw;
}
void ro_view_hook(void)
{
    const uint32_t sp = (uint32_t)RG8(0xE8);
    if (ro_draw_now() && (uint32_t)RG8(0x80) == RO_VIEW_RACE) {
        int s23_gl_wide(void); const int ex = s23_gl_wide();
        static const double far_[3] = { 1, 1.5, 2.5 };
        const double k = far_[ro_draw], h = (double)(uint16_t)RG8(0x28) * 3.14159265358979 / 65536.0, w = ex > 0 ? atan(tan(h) * (320.0 + ex) / 320.0) : h;
        const double det = k * w / h;
        if (ex > 0) RS8(0x20, RG8(0x20) * 320 / (uint32_t)(320 + ex));      /* (as high as before) */
        RS8(0x28, (uint64_t)(w * 65536.0 / 3.14159265358979));
        RS8(0x30, (uint64_t)((double)(uint32_t)RG8(0x30) * k));
        RS8(0x38, (uint64_t)((double)(uint32_t)RG8(0x38) * det));
        rr_write(sp + 0x10, 4, (uint32_t)((double)rr_read(sp + 0x10, 4) * det));
    }
    L_8004FCA8_at(0x8004FCA8u);
}
/* FUN_80050338, called next: the view's edges on the ground, up to 6 of { normal x, -, z, a point on it, offset, kind }. The normals are whole
 * 1/128ths, and an edge between two far corners is laid through one of THEM: the rounding moves it at the camera by up to 1/128 of the
 * distance, inwards too -- 460 units in the arcade's demo, 1150 at 2.5 times as far: road and cars beside the camera gone (the wooden
 * bridge). Every edge is moved out by as much as the rounding can be. */
void L_80050338_at(uint32_t pc);
void ro_view_edges_hook(void)
{
    L_80050338_at(0x80050338u);
    if (!ro_draw_now() || (uint32_t)RG8(0x80) != RO_VIEW_RACE) return;
    const int n = (int)rr_read(0x80227E68u, 4);
    for (int i = 0; i < n && i < 6; i++) {
        const uint32_t e = 0x80227DA8u + 32u * (uint32_t)i;
        const int dx = (int)(rr_read(e + 0xC, 4) - rr_read(0x80227D68u, 4)), dz = (int)(rr_read(e + 0x14, 4) - rr_read(0x80227D70u, 4));
        rr_write(e + 0x18, 4, (uint32_t)rr_read(e + 0x18, 4) + (uint32_t)(abs(dx) + abs(dz)));
    }
}
/* FUN_800523b4: the cars in view share 6000 polygons (less what is at gp - 0x2400); over that, all of them drop to rougher models. The cars
 * further off that a longer view adds took the detail from the one beside the camera: more to share, each still by its distance. */
void L_800523B4_at(uint32_t pc);
void ro_car_budget_hook(void)
{
    const uint32_t less = (uint32_t)RG8(0xE0) - 0x2400u, was = (uint32_t)rr_read(less, 4);
    if (ro_draw_now()) rr_write(less, 4, was - 18000u);
    L_800523B4_at(0x800523B4u);
    if (ro_draw_now()) rr_write(less, 4, was);
}
static int nc_rows(void) { return 3; }
extern int s23_stencil_checker;                                  /* ../s23/src/s23_render.c (s23_game.stencil_blend) */
static void nc_text(int r, char *l, size_t ln, char *v, size_t vn)
{
    static const char *names[4] = { "Auto", "Webcam", "Photo file", "Off" };
    if (r == 2) { static const char *far_name[3] = { "arcade", "far", "farthest" }; snprintf(l, ln, "Draw distance"); snprintf(v, vn, "%s", far_name[ro_draw_now()]); return; }
    if (r == 1) { snprintf(l, ln, "See-through graphics"); snprintf(v, vn, "%s", s23_stencil_checker ? "checker (as the board draws it)" : "smooth (as a CRT shows it)"); return; }
    snprintf(l, ln, "NamCam photo"); snprintf(v, vn, "%s", names[src_now()]);
}
static void nc_change(int r, int dir)
{
    if (r == 2) { ro_draw = (ro_draw_now() + (dir < 0 ? 2 : 1)) % 3; eng_cfg_set_int("draw_distance", ro_draw); return; }
    if (r == 1) { s23_stencil_checker = !s23_stencil_checker; eng_cfg_set_int("seethrough_checker", s23_stencil_checker); return; }
    namcam_src = (src_now() + (dir < 0 ? 3 : 1)) & 3; eng_cfg_set_int("namcam_source", namcam_src);
}
static void nc_notes(void (*line)(const char *, ...))
{
    photo_load();
    line("Draw distance: how far the scenery reaches (arcade = as the cabinet).");
    line("NamCam: your picture, taken after you pick your car.");
    line("Auto = photo.jpg/.png/.bmp beside the .exe, else webcam.");
    line("Photo file: %s   Webcam: %s", photo_name[0] ? photo_name : "none", ro_cam_failed() ? "none found" : "ready");
}
static const eng_ui_page namcam_page = { NULL, 540, 150, 26, nc_rows, NULL, NULL, nc_text, nc_change, nc_notes };
static void ro_menu_pages(void) { if (eng_cfg_int("seethrough_checker", 0)) s23_stencil_checker = 1; eng_ui_add_page(&namcam_page); }

const s23_game_t s23_game = {
    .normal_signed = 1,                           /* the light on rounded surfaces (s23_game.h) */
    .title = "Race On!", .tag = "raceon", .window_title = "Race On!", .mame_set = "raceon",
    .zip_help = "MAME's raceon.zip (Race On!, World, RO2 Ver. A) and namco_asca5.zip",
    .zips = zips, .nzips = (int)(sizeof zips / sizeof zips[0]), .chips = chips, .nchips = (int)(sizeof chips / sizeof chips[0]),
    .twin = 0, .evo2 = 0,
    .clock = 169344000u,                          /* BUSCLOCK * 5, as System 23 */
    .px_num = 200, .px_den = 1323,                /* 25.6 MHz / 169.344 MHz */
    .sub_div = 10,                                /* 16.9344 MHz */
    .io_num = 64, .io_den = 735,                  /* 14.7456 MHz */
    .c352_div = 1920,                             /* 88200 Hz */
    .ip = { [S23_SRC_VBLANK] = S23_IP(0), [S23_SRC_C361] = S23_IP(1), [S23_SRC_SUB] = S23_IP(1), [S23_SRC_C435] = S23_IP(2),
            [S23_SRC_C422] = S23_IP(3), [S23_SRC_RS232] = S23_IP(4), [S23_SRC_TIMER] = S23_IP(5) },   /* RS232 = the STR PCB's port */
    .boot_size = 0x400000, .rom_boot = rom_boot, .rom_sub = rom_sub, .rom_io = rom_io, .io_rom_size = 0x4000, .c417_status = 0x008E, .depth_default = 0,
    .data_rom = { { "ro1mtah.2j", "ro1mtal.2h" }, { NULL, NULL } },
    .text_checker = 1,                            /* GAME OVER: its text-layer checker plate drawn see-through (the same Options row) */
    .stencil_blend = 1,                          /* GAME OVER's screen-door checker drawn see-through (Options: See-through graphics) */
    .pal_state46 = 1,                            /* each car's paint palette from the C435 state 4.6 */
    .mirror_keep = 1,                             /* the cars in the rear-view mirror on the same side as the road */
    .irq_prompt = 1, .vp_front0 = 1,             /* THE LAYERS: the viewport word's low 3 bits, lower in front. The game sends each stretch's word from the
                                                  * C435's interrupt ("stretch done"): taken at once it belongs to the models after it, late it fell among them.
                                                  * This puts right the course and car cards over the brick wall, the camera sign over its arrows, the photo box and
                                                  * the mirror over the road, the photos on RACE RESULTS (until 2026-12-28: four separate fixes, one per screen) */
    .lmode2_ambient = 1, .zbias_scale = ro_zbias_scale, .rec_analog = 3,
    .pfade_fog_only = 1,                          /* the C404 polygon fade (the course preview fading in after a change: 01, 0D, 19 ...) only on fogged polygons -- on all, the whole course select blinked black for a frame (the user) */
    .npt = 4, .pt_straight = 1, .pt_rom = { { "ro1pt0h.7a", "ro1pt0l.7c" }, { "ro1pt1h.5a", "ro1pt1l.5c" }, { "ro1pt2h.4a", "ro1pt2l.4c" }, { "ro1pt3h.3a", "ro1pt3l.3c" } },
    .ccrl = "ro1ccrl.7f", .ccrh = "ro1ccrh.7e", .cg = { "ro1cgll.4m", "ro1cglm.4k", "ro1cgum.4j", "ro1cguu.4f" },
    .wave = { "ro1wavel.2c", "ro2waveh.2a" },
    .io_asca = 1, .asca_in = ro_asca_in, .mem_read = ro_read, .mem_write = ro_write,
    .input = &ro_input, .menu_pages = ro_menu_pages, .list_hook = ro_list_hook,
    .photo_page = 0x1F000,                        /* the NamCam photos: the GMEN board supplies this texture page (palette 0x7E), as Gunmen Wars' */
};
/* no picture: every photo grey (Gunmen Wars' no-camera look) */
__attribute__((constructor)) static void ro_photo_init(void) { for (int i = 0; i < S23_PHOTO_W * 256; i++) s23_photo_tex[i] = 0x808080; s23_photo_gen++; }

/* RECOMP ACHIEVEMENTS (docs/achievements-checklist.md; the list: packaging/achievements/raceon.json) */
#include "s23_ach.h"
#include "../../engine/eng_lamps.h"
static void ach_frame(void)   /* 0x2B2A82 the phase (0 before, 1 the race, 2 over the line, 4 time up, 5 results), 0x2B2A4B the position, 0x2B2A52 the lap; all still in the demo */
{
    s23_hold(0, 0x2B2A5A, 1);   /* practice: the clock stands still */
    static int was, lap; const int ph = (int)s23_a16(0x2B2A82), pos = (int)s23_a8(0x2B2A4B), l = (int)s23_a16(0x2B2A52);
    if (ph == 1 && was != 1) { rl_ach_event("race_start"); rl_ach_presence("Racing"); }
    if (ph != 1 && was == 1) rl_ach_presence("Between races");
    if (ph == 1 && was == 1) eng_ach_mark(&lap, l, 2, "lap"); else lap = l;
    eng_leader(ph == 1, pos);
    if (ph == 2 && was == 1) { rl_ach_event("finish"); if (pos >= 1 && pos <= 3) rl_ach_event("top3"); if (pos == 1) rl_ach_event("win"); }
    was = ph;
}
const s23_ach_t s23_ach = { "raceon", ach_frame };
