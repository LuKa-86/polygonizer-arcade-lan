/* f2_game.c -- FINAL FURLONG 2's table for the System 23 host (../s23/include/s23_game.h): MAME's finfurl2 set (World, FFS2 Ver. A),
 * Super System 23 with the GMEN board and the ASCA-3A I/O board (values from MAME's namcos23.cpp finfurl2_state, ROM_START(finfurl2),
 * INPUT_PORTS_START(finfurl2)). The machine is Race On!'s (GMEN, src/f2_gmen.c = raceon/src/ro_gmen.c) with Motocross Go!'s I/O board.
 * MAME: "MACHINE_NODEVICE_LAN" -- the cabinets link (up to 8 horses): src/f2_link.c, the GMEN boards' 1394 bus between PCs. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "s23_game.h"
#include "s23_host.h"

static const eng_rom_t chips[] = {
    { "ffs2vera.ic2", 0x200000, NULL, NULL, 0x13CBC545 }, { "ffs2vera.ic1", 0x200000, NULL, NULL, 0x5B04E4F2 },
    { "ffs1vera.ic3", 0x80000, NULL, NULL, 0x9FD69BBD },  { "asca-3a.ic14", 0x40000, NULL, NULL, 0x8E9266E5 },
    { "ffs1mtah.2j", 0x800000, NULL, NULL, 0xF336D81D }, { "ffs1mtal.2h", 0x800000, NULL, NULL, 0x98730AD5 },
    { "ffs1mtbh.2m", 0x800000, NULL, NULL, 0x0F42C93B }, { "ffs1mtbl.2f", 0x800000, NULL, NULL, 0x0ABC9E50 },
    { "ffs1cgll.4m", 0x800000, NULL, NULL, 0x171BBA76 }, { "ffs1cglm.4k", 0x800000, NULL, NULL, 0x48ACF207 },
    { "ffs1cgum.4j", 0x800000, NULL, NULL, 0x77447199 }, { "ffs1cguu.4f", 0x800000, NULL, NULL, 0x52C0A19F },
    { "ffs1ccrl.7f", 0x200000, NULL, NULL, 0xFFBCFEC1 }, { "ffs1ccrh.7e", 0x200000, NULL, NULL, 0x8BE4AEB4 },
    { "ffs1pt0h.7a", 0x400000, NULL, NULL, 0x6F9DA966 }, { "ffs1pt0l.7c", 0x400000, NULL, NULL, 0x63D80064 },
    { "ffs1pt1h.5a", 0x400000, NULL, NULL, 0x180EDC67 }, { "ffs1pt1l.5c", 0x400000, NULL, NULL, 0x21948286 },
    { "ffs1pt2h.4a", 0x400000, NULL, NULL, 0xF5664030 }, { "ffs1pt2l.4c", 0x400000, NULL, NULL, 0x8CF96442 },
    { "ffs1pt3h.3a", 0x400000, NULL, NULL, 0x81C675EE }, { "ffs1pt3l.3c", 0x400000, NULL, NULL, 0xA3541604 },
    { "ffs1wavel.2c", 0x800000, NULL, NULL, 0x67BA16CF }, { "ffs1waveh.2a", 0x800000, NULL, NULL, 0x178E8BD3 },
};
static const char *const zips[] = { "finfurl2.zip", "namco_asca3a.zip" };

int s23_rom_read(const char *dir, const char *name, uint8_t *dst, size_t n);   /* ../s23/src/s23_rom.c */

/* the boot image (4 MB at 0x1FC00000): .ic2 and .ic1 byte-interleaved, .ic2 first (MAME ROM_LOAD16_BYTE) */
static int rom_boot(const char *dir, uint8_t *boot)
{
    uint8_t *a = malloc(0x200000), *b = malloc(0x200000);
    const int ok = a && b && s23_rom_read(dir, "ffs2vera.ic2", a, 0x200000) && s23_rom_read(dir, "ffs2vera.ic1", b, 0x200000);
    if (ok) for (uint32_t k = 0; k < 0x200000; k++) { boot[2 * k] = a[k]; boot[2 * k + 1] = b[k]; }
    free(a); free(b);
    return ok;
}
/* the sub-CPU's (H8/3002) program: ffs1vera.ic3 (both sets share it), word-swapped (MAME ROM_LOAD16_WORD_SWAP) */
static int rom_sub(const char *dir, uint8_t *dst, size_t n)
{
    if (n < 0x80000 || !s23_rom_read(dir, "ffs1vera.ic3", dst, 0x80000)) return 0;
    for (uint32_t k = 0; k < 0x80000; k += 2) { const uint8_t t = dst[k]; dst[k] = dst[k + 1]; dst[k + 1] = t; }
    return 1;
}
/* the I/O board's (ASCA-3A, H8/3334) program: the first n bytes of asca-3a.ic14 (256 KB; the code is in the first 8 KB), as Motocross Go!'s */
static int rom_io(const char *dir, uint8_t *dst, size_t n)
{
    uint8_t *all = malloc(0x40000);
    const int ok = all && n <= 0x40000 && s23_rom_read(dir, "asca-3a.ic14", all, 0x40000);
    if (ok) memcpy(dst, all, n);
    free(all);
    return ok;
}

/* ---- the GMEN board, main-CPU side (MAME namcoss23_gmen_state::mips_map); the SH-2 behind it: src/f2_gmen.c ---- */
extern uint8_t f2_gmen_ram[0x10000 + 4];
void f2_gmen_reset_release(void), f2_gmen_command_written(void), f2_gmen_run(uint64_t main_now);
uint64_t s23_cycles_now(void);
static uint32_t be_rd(const uint8_t *p, int n) { uint32_t v = 0; for (int i = 0; i < n; i++) v = v << 8 | p[i]; return v; }
static void be_wr(uint8_t *p, int n, uint32_t v) { for (int i = n - 1; i >= 0; i--) { p[i] = (uint8_t)v; v >>= 8; } }
static int f2_read(uint32_t p, int size, uint32_t *v)
{
    if (p >= 0x0E400000u && p < 0x0E800000u) f2_gmen_run(s23_cycles_now());          /* the SH-2 catches up with the main CPU first */
    if (p >= 0x0E700000u && p + (uint32_t)size <= 0x0E710000u) { *v = be_rd(f2_gmen_ram + (p - 0x0E700000u), size); return 1; }
    if (p >= 0x0E400000u && p < 0x0E400004u) { f2_gmen_reset_release(); *v = 0; return 1; }   /* sh2_trigger_r: the SH-2 out of reset */
    if (p >= 0x0E600000u && p < 0x0E600004u) { *v = size == 4 ? 1 : 0; return 1; }          /* mips_sh2_unk_r: 0x00000001 */
    return 0;
}
static int f2_write(uint32_t p, int size, uint32_t v)
{
    if (p >= 0x0E700000u && p + (uint32_t)size <= 0x0E710000u) {
        f2_gmen_run(s23_cycles_now());
        be_wr(f2_gmen_ram + (p - 0x0E700000u), size, v);
        { void f2_shwatch(int who, uint32_t off, int n, uint32_t v); f2_shwatch(0, p - 0x0E700000u, size, v); }   /* $F2_SHWATCH (src/f2_gmen.c) */
        { static int on = -1; static unsigned cnt[256]; static uint32_t lastf; extern uint32_t rr_frame; if (on < 0) on = getenv("F2_MWCOUNT") != NULL;   /* TEST: main writes per 256-byte block, every 300 frames */
          if (on) { cnt[(p >> 8) & 0xFF]++; if (rr_frame / 300 != lastf) { lastf = rr_frame / 300; fprintf(stderr, "[MW] f%u", rr_frame); for (int i = 0; i < 256; i++) if (cnt[i]) fprintf(stderr, " %02X00:%u", i, cnt[i]); fprintf(stderr, "\n"); memset(cnt, 0, sizeof cnt); } } }
        /* mips_to_sh2_shared_w: a command at +0x20 (the high half written, below 0x0100) interrupts the SH-2 (IRQ6) */
        if (p == 0x0E700020u && (size == 4 ? (v >> 24) == 0 : size == 2 && (v >> 8) == 0)) f2_gmen_command_written();
        return 1;
    }
    if (p >= 0x0100005Cu && p < 0x01000060u) { s23_irq_set(S23_SRC_C361, 0); return 1; }      /* Super System 23: C361 acknowledge */
    return 0;
}
/* THE LINK: src/f2_link.c (Gunmen Wars' GMEN-board link). Each board needs its own PCB ID or they do not link: while linked, this
 * cabinet's number - 1 */
/* the test menu's GAME OPTIONS > PCB ID (1 MAGIC .. 8) = the PLAYER this cabinet is; two alike never race together. The settings are blocks of
 * 60 bytes in the backup RAM (0x80 apart, a byte in each halfword's low half; then their sum and their xor), all kept twice, the second set
 * 0x1400 on (0x800212C0 reads one, falling back on the second). Block 1 is loaded at 0x802ABBA0: 2 (its version), the difficulty, and the
 * PCB ID at +4 -- which the main program also hands to the link board (0x80024ED0). Kept at this cabinet's number until the link is up:
 * a blank backup gets the defaults, ID 0 on every cabinet, around frame 1113.
 * (2026-12-18: an earlier version wrote 4 bytes off, into the list of cabinets linked at 0x8024AE40, and forced the board's number by hand;
 * every cabinet stayed player 1 and raced alone, and with IDs set by hand the board and the game disagreed and the others crashed) */
void f2_link_pcb_id(int me)
{
    extern uint32_t rr_frame; extern uint8_t s23_ram[]; uint8_t *s23_vram_ptr(uint32_t);
    if (rr_frame >= 1300 || me < 0 || me > 7) return;
    for (int c = 0; c < 2; c++) {
        uint8_t *b = s23_vram_ptr(0x06000080u + 0x1400u * (uint32_t)c); if (!b) return;
        unsigned sum = 0, x = 0; for (int i = 0; i < 60; i++) { sum += b[2 * i + 1]; x ^= b[2 * i + 1]; }
        if (b[125] != (uint8_t)sum || b[127] != (uint8_t)x || b[3] != 2 || (b[9] == 0 && b[11] == me)) continue;   /* not a saved block, or right already */
        fprintf(stderr, "[LINK] f%u PCB ID %d -> %d (cabinet %d)%s\n", rr_frame, (b[9] << 8 | b[11]) + 1, me + 1, me + 1, c ? ", second copy" : "");
        sum -= b[9] + b[11]; x ^= b[9] ^ b[11]; b[9] = 0; b[11] = (uint8_t)me; sum += me; x ^= me; b[125] = (uint8_t)sum; b[127] = (uint8_t)x;
    }
    uint8_t *r = s23_ram + 0x2ABBA0;                      /* the program's own copy, once loaded */
    if (be_rd(r, 2) == 2 && be_rd(r + 4, 2) != (uint32_t)me) be_wr(r + 4, 2, (uint32_t)me);
}

/* ---- THE CONTROLS (MAME finfurl2 ports through namco_asca_1_device::in_r): the saddle's SWING (rocking it to gallop) on A/D 0, the
 * HANDLE (the reins, left / right) on A/D 1; switches: Enter, the two whips, Select up / down, coin, test.
 * MAME JVS_PLAYER1 -> in_r(0): bit 15 (Whip R) -> 5, bit 0 (Whip L) -> 4, bit 1 (Enter) -> 3, bit 4 (Down) -> 2, bit 5 (Up) -> 1, test -> 0;
 * the coin -> in_r(2) bit 3. The A/D reads the 16-bit JVS value >> 6 (namco_asca_1_device::adc_r: & 0xFFC0 >> 6). */
#include <SDL2/SDL.h>
#include "ss22_input.h"
extern uint16_t s23_inputs;
extern uint16_t (*s23_asca_analog)(int ch);
#define F2_IN_COIN    0x0001
#define F2_IN_SERVICE 0x0004
#define F2_IN_TEST    0x0008
#define F2_IN_WHIP_L  0x0010
#define F2_IN_WHIP_R  0x0020
#define F2_IN_ENTER   0x0040
#define F2_IN_UP      0x0080
#define F2_IN_DOWN    0x0100
#define F2_IN_GALLOP  0x0200   /* ours, not the board's: held, it rocks the saddle for you (f2_analog) */
#define F2_IN_GRAPH   0x0400   /* ours: shows / hides the riding graph (src/f2_graph.c) */
static uint8_t f2_asca_in(int n, int test_on)
{
    const uint16_t in = s23_inputs;
    switch (n) {
    case 0: return (uint8_t)~((!!(in & F2_IN_WHIP_R)) << 5 | (!!(in & F2_IN_WHIP_L)) << 4 | (!!(in & F2_IN_ENTER)) << 3 |
                              (!!(in & F2_IN_DOWN)) << 2 | (!!(in & F2_IN_UP)) << 1 | test_on);
    case 1: return 0xFF;
    case 2: return (uint8_t)~((!!(in & F2_IN_COIN)) << 3);
    default: return (uint8_t)~0x03;                 /* both coin counters connected */
    }
}
/* the shared controls give a wheel (0x001..0x3FF, centre 0x200) and two pedals (0..0x3FF): the wheel is the HANDLE, the pedals rock
 * the SWING forward (pedal 1) and back (pedal 2).
 * HANDLE: MAME's port is 0x5000..0xB000 (centre 0x8000) REVERSED, then + 0xC000 (finfurl2_state::handle_r, 16 bits): left reads 0x7000,
 * centre 0x4000, right 0x1000 -- the A/D's 0x1C0 / 0x100 / 0x040.
 * SWING: the full 16 bits, centre 0x8000 (A/D 0x200), FORWARD = LOW (measured: the test menu's I/O TEST > SWING TEST reads A/D 0x000 as
 * "FORWARD"; the handle's 0x040 reads "3000 RIGHT OK", the full travel). $F2_SWING=rev flips the swing */
static unsigned wheel = 0x200, push, pull;
#include "eng_cfg.h"
#include "eng_ui.h"
/* THE GALLOP BUTTON, an accelerator. Measured (16 races from one gate, the game's own numbers: src/f2_graph.c): with a stride of 30 frames or
 * less the game's EFFORT is how far the saddle swings, and the horse's speed follows it -- 15 % of the travel 415-435, 30 % 460 (the pack runs at 462),
 * 45 % 468, 60 % and more 482 (flat out: TOO FAST!, the stamina gone before the finish). So the stride is fixed and the button builds the
 * SWING: held, up to the cruise level (Riding page; 35 % then flat out and whips from the sprint point = a photo finish, 45 % = 7th); with Rock forward, flat out (the spurt); with Rock back, half the cruise; let go, it dies away */
#define F2_STRIDE 24
static int cruise;                              /* % of the travel, 25..70 */
static int f2_cruise(void) { if (!cruise) { const char *t = getenv("F2_TAMP"); /* TEST: a headless run reads no settings file */ cruise = t ? atoi(t) : eng_cfg_int("gallop_cruise", 35); if (cruise < 25 || cruise > 70) cruise = 35; } return cruise; }
static float swing;                             /* now, % */
static void f2_swing_step(void)                 /* once a frame */
{
    const int held = (s23_inputs & F2_IN_GALLOP) != 0;
    static long sa = -2, sb; if (sa == -2) { S23_SS_ENV(sa); S23_SS_ENV(sb); sa = -1; const char *e = getenv("F2_TSPURT"); if (e) sscanf(e, "%ld:%ld", &sa, &sb); }   /* TEST: from:to = Rock forward held */
    const int spurt = push > 0x100 || (sa >= 0 && (long)rr_frame >= sa && (long)rr_frame <= sb);
    const float want = !held ? 0.f : spurt ? 100.f : pull > 0x100 ? f2_cruise() * 0.5f : (float)f2_cruise();
    if (swing < want) { swing += 2.0f; if (swing > want) swing = want; }        /* flat out in under a second */
    else if (swing > want) { swing -= 1.0f; if (swing < want) swing = want; }   /* easing off takes longer */
}
static uint16_t f2_analog(int ch)
{
    { extern int s23_rec_analog_replay; extern uint16_t s23_analog_in[8];   /* a replay drives from the recording (s23_main.c session_rec) */
      if (s23_rec_analog_replay) { wheel = s23_analog_in[0]; push = s23_analog_in[1]; pull = s23_analog_in[2]; } }
    static int rev = -1; if (rev < 0) { const char *e = getenv("F2_SWING"); rev = e && !strcmp(e, "rev"); }
    /* TEST: $F2_TSWING / $F2_THANDLE = from:to:hex -- that A/D value (0-3FF) on frames from..to (the I/O test's readings) */
    /* $F2_TGALLOP = from:to:period -- the swing rocks full forward / full back, a triangle wave of that many frames (a scripted rider) */
    { static long a[3] = { -2, -2, -2 }, z[3]; static unsigned v[3]; extern uint32_t rr_frame;
      for (int k = 0; k < 3; k++) if (a[k] == -2) { S23_SS_ENV(a); S23_SS_ENV(z); S23_SS_ENV(v); a[k] = -1;
          const char *e = getenv(k == 2 ? "F2_TGALLOP" : k ? "F2_THANDLE" : "F2_TSWING"); if (e) sscanf(e, k == 2 ? "%ld:%ld:%u" : "%ld:%ld:%x", &a[k], &z[k], &v[k]); }
      if (ch == 0 && a[2] >= 0 && v[2] > 1 && (long)rr_frame >= a[2] && (long)rr_frame <= z[2]) {
          const unsigned ph = (rr_frame - (uint32_t)a[2]) % v[2], half = v[2] / 2;
          const unsigned t = ph < half ? ph * 0x3FF / half : (v[2] - ph) * 0x3FF / (v[2] - half);
          return (uint16_t)(0x3FF - t); }
      if (ch < 2 && a[ch] >= 0 && (long)rr_frame >= a[ch] && (long)rr_frame <= z[ch]) return (uint16_t)v[ch]; }
    if (ch == 0) {
        static uint32_t last; static uint16_t ph;
        if (rr_frame != last) { last = rr_frame; f2_swing_step(); ph = (uint16_t)(ph + 65536 / F2_STRIDE); }
        if (swing > 0.f && ((s23_inputs & F2_IN_GALLOP) || (push <= 0x100 && pull <= 0x100))) {   /* (let go and rocked by hand: the hand has it) */
            const int t = ph < 0x8000 ? ph : 0xFFFF - ph;               /* 0..0x7FFF..0: back to forward and back again */
            const int s = 0x200 + (int)((0x1FF - t * 0x3FF / 0x7FFF) * swing / 100.f);
            return (uint16_t)(rev ? 0x3FF - s : s);
        }
    }
    if (ch == 0) {
        int s = 0x200 - ((int)push - (int)pull) / 2;   /* forward (pedal 1) -> low; 0x001..0x3FF */
        if (s < 0) s = 0; if (s > 0x3FF) s = 0x3FF;
        return (uint16_t)(rev ? 0x3FF - s : s);
    }
    if (ch == 1) return (uint16_t)(0x100 - ((int)wheel - 0x200) * 0xC0 / 0x1FF);   /* left (low wheel) -> high */
    return 0x200;
}
__attribute__((constructor)) static void f2_controls_init(void) { s23_asca_analog = f2_analog; }
static const ss22_action f2_actions[] = {
    { "Insert coin",     "coin",     SDL_SCANCODE_5,      SDL_SCANCODE_6,       F2_IN_COIN,   0, SS22_PAD(SDL_CONTROLLER_BUTTON_BACK) },
    { "Enter / Start",   "enter",    SDL_SCANCODE_1,      SDL_SCANCODE_RETURN,  F2_IN_ENTER,  0, SS22_PAD(SDL_CONTROLLER_BUTTON_START) | SS22_PAD(SDL_CONTROLLER_BUTTON_A) },
    { "Whip left",       "whip_l",   SDL_SCANCODE_Z,      SDL_SCANCODE_UNKNOWN, F2_IN_WHIP_L, 0, SS22_PAD(SDL_CONTROLLER_BUTTON_LEFTSHOULDER) },
    { "Whip right",      "whip_r",   SDL_SCANCODE_X,      SDL_SCANCODE_UNKNOWN, F2_IN_WHIP_R, 0, SS22_PAD(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) },
    { "Rein left",       "left",     SDL_SCANCODE_LEFT,   SDL_SCANCODE_A,       0, SS22_AX_WHEEL_LEFT,  0 },
    { "Rein right",      "right",    SDL_SCANCODE_RIGHT,  SDL_SCANCODE_D,       0, SS22_AX_WHEEL_RIGHT, 0 },
    { "Rock forward",    "push",     SDL_SCANCODE_UP,     SDL_SCANCODE_W,       0, SS22_AX_PEDAL1, 0 },
    { "Rock back",       "pull",     SDL_SCANCODE_DOWN,   SDL_SCANCODE_S,       0, SS22_AX_PEDAL2, 0 },
    { "Gallop",          "gallop",   SDL_SCANCODE_SPACE,  SDL_SCANCODE_UNKNOWN, F2_IN_GALLOP, 0, SS22_PAD(SDL_CONTROLLER_BUTTON_B) },
    { "Riding graph",    "graph",    SDL_SCANCODE_G,      SDL_SCANCODE_UNKNOWN, F2_IN_GRAPH, 0, 0 },
    { "Select up",       "sel_up",   SDL_SCANCODE_PAGEUP,   SDL_SCANCODE_UNKNOWN, F2_IN_UP,   0, SS22_PAD(SDL_CONTROLLER_BUTTON_DPAD_UP) },
    { "Select down",     "sel_down", SDL_SCANCODE_PAGEDOWN, SDL_SCANCODE_UNKNOWN, F2_IN_DOWN, 0, SS22_PAD(SDL_CONTROLLER_BUTTON_DPAD_DOWN) },
    { "Service",         "service",  SDL_SCANCODE_9,      SDL_SCANCODE_UNKNOWN, F2_IN_SERVICE, 0, 0 },
    { "Test",            "test",     SDL_SCANCODE_F2,     SDL_SCANCODE_UNKNOWN, F2_IN_TEST,    0, 0 },
    { "Test menu choose", "op_enter", SDL_SCANCODE_HOME, SDL_SCANCODE_UNKNOWN, F2_IN_ENTER, 0, 0 },
};
static void f2_send_inputs(uint16_t pressed, unsigned w, unsigned p1, unsigned p2)
{
    static int scripted = -1; if (scripted < 0) scripted = getenv("S23_PRESS") != NULL || getenv("S23_REPLAY") != NULL;
    extern uint16_t s23_analog_in[8]; extern int s23_rec_analog_replay;
    if (!s23_rec_analog_replay) { s23_analog_in[0] = (uint16_t)w; s23_analog_in[1] = (uint16_t)p1; s23_analog_in[2] = (uint16_t)p2; }
    wheel = w; push = p1; pull = p2;
    if (!scripted) s23_inputs = pressed;
}
static const ss22_input_game f2_input = {
    .actions = f2_actions, .n = (int)(sizeof f2_actions / sizeof *f2_actions),
    .wheel_min = 0x001, .wheel_max = 0x3FF, .wheel_key_span = 0x1FF, .wheel_step = 12,
    .pedal_max = { 0x3FF, 0x3FF }, .pedal_step = 48,
    .notes = { "Enter, then press the new key (Esc cancels)",
               "Pad: left stick reins, RT / LT rock the saddle, hold B to gallop, LB / RB whips, A / Start enter, Back coin", NULL },
    .send = f2_send_inputs, .test_bit = F2_IN_TEST, .service_bit = F2_IN_SERVICE,
    .stick_turn = 1,                        /* Stick turn speed: Wheel-like (the reins are a handle the rider turns) */
};

/* DISTANT RIDERS. The game draws each rider at one of 53 detail levels (0x800122C4, a jump table at 0x800C2A48: level -> the parts to draw),
 * picked by distance and by how many horses are ahead. Level 33 is the whole rider; 34-36 (and 18-20, 50-52: other view angles) leave parts
 * out, down to a rump, hind legs and a seat floating over it at 36 -- made for the arcade monitor (the user, 2026-12-18: "the riders / horses
 * lose body parts"). Full: those levels take the whole rider's entry. Original: the game's own table. Only an entry holding one of the
 * table's own values is touched (the program is loaded, whatever the frame) */
static int far_full = -1;                       /* Riding page: 1 = full (the default), 0 = original */
static void f2_detail(void)
{
    extern uint8_t s23_ram[];
    static const struct { uint8_t lv; uint32_t orig; } t[9] = { { 18, 0x800122FCu }, { 19, 0x8001233Cu }, { 20, 0x8001235Cu }, { 34, 0x8001237Cu },
        { 35, 0x800123A0u }, { 36, 0x80012414u }, { 50, 0x800123DCu }, { 51, 0x80012400u }, { 52, 0x80012414u } };
    if (far_full < 0) { const char *e = getenv("F2_TFAR"); far_full = (e ? atoi(e) : eng_cfg_int("distant_riders", 1)) != 0; }   /* F2_TFAR: tests */
    for (int i = 0; i < 9; i++) { uint8_t *p = s23_ram + 0x0C2A48 + 4 * t[i].lv; const uint32_t v = be_rd(p, 4), want = far_full ? 0x800123B4u : t[i].orig;
        if (v != want && (v == t[i].orig || v == 0x800123B4u)) be_wr(p, 4, want); }
}
void f2_graph_sample(void); int f2_graph_on(void); void f2_graph_set(int on); void f2_graph_init(void);   /* src/f2_graph.c */
/* the GMEN board runs at least once a frame. Alone it only ran when the main program touched it, so after a loading pause it had 24 frames
 * to make up in one go: a stutter of 100 ms. Linked, the link already runs it every slice, in its own order */
static void f2_vblank(void)
{
    int f2_link_nodes(void); if (!f2_link_nodes()) f2_gmen_run(s23_cycles_now());
    f2_detail(); f2_graph_sample();
    static int was; const int now = (s23_inputs & F2_IN_GRAPH) != 0; if (now && !was) f2_graph_set(!f2_graph_on()); was = now;
}

/* the Riding page */
static int rd_rows(void) { return 3; }
static void rd_text(int r, char *l, size_t ln, char *v, size_t vn)
{
    if (r == 0) { snprintf(l, ln, "Gallop, held"); snprintf(v, vn, "%d%% of a full swing%s", f2_cruise(), f2_cruise() == 35 ? "  (default)" : ""); }
    else if (r == 1) { snprintf(l, ln, "Riding graph"); snprintf(v, vn, "%s", f2_graph_on() ? "On" : "Off"); }
    else { snprintf(l, ln, "Distant riders"); snprintf(v, vn, "%s", far_full ? "Full detail" : "Original (parts left out)"); }
}
static void rd_change(int r, int dir)
{
    if (r == 0) { int c = f2_cruise() + (dir < 0 ? -5 : 5); if (c > 70) c = 25; if (c < 25) c = 70; cruise = c; eng_cfg_set_int("gallop_cruise", c); }
    else if (r == 1) f2_graph_set(!f2_graph_on());
    else { far_full = !far_full; eng_cfg_set_int("distant_riders", far_full); }
}
static void rd_notes(void (*line)(const char *, ...))
{
    line("Hold Gallop (Space / pad B) to build up to this pace.");
    line("Let go: the horse slows down.");
    line("+ Rock forward: flat out (the spurt). + Rock back: easier.");
    line("35%% keeps up with the pack; 60%% and up tires the horse.");
    line("Riding graph (G): your speed, the pack's, and the stamina left.");
}
static const eng_ui_page riding_page = { "Riding", 620, 130, 26, rd_rows, NULL, NULL, rd_text, rd_change, rd_notes };
extern const eng_ui_page f2_link_page;   /* src/f2_link.c */
static void f2_menu_pages(void) { f2_graph_init(); eng_ui_add_page(&riding_page); eng_ui_add_page(&f2_link_page); }
extern const s23_link_ops f2_link_ops;

const s23_game_t s23_game = {
    .title = "Final Furlong 2", .tag = "finfurl2", .window_title = "Final Furlong 2", .mame_set = "finfurl2",
    .zip_help = "MAME's finfurl2.zip (Final Furlong 2, World, FFS2 Ver. A) and namco_asca3a.zip",
    .zips = zips, .nzips = (int)(sizeof zips / sizeof zips[0]), .chips = chips, .nchips = (int)(sizeof chips / sizeof chips[0]),
    .twin = 0, .evo2 = 0,
    .clock = 169344000u,                          /* BUSCLOCK * 5, as System 23 */
    .px_num = 200, .px_den = 1323,                /* 25.6 MHz / 169.344 MHz */
    .sub_div = 10,                                /* 16.9344 MHz */
    .io_num = 64, .io_den = 735,                  /* 14.7456 MHz */
    .c352_div = 1920,                             /* 88200 Hz */
    .ip = { [S23_SRC_VBLANK] = S23_IP(0), [S23_SRC_C361] = S23_IP(1), [S23_SRC_SUB] = S23_IP(1), [S23_SRC_C435] = S23_IP(2),
            [S23_SRC_C422] = S23_IP(3), [S23_SRC_RS232] = S23_IP(4), [S23_SRC_TIMER] = S23_IP(5) },
    .boot_size = 0x400000, .rom_boot = rom_boot, .rom_sub = rom_sub, .rom_io = rom_io, .io_rom_size = 0x4000, .c417_status = 0x008E, .depth_default = 0,
    .data_rom = { { "ffs1mtah.2j", "ffs1mtal.2h" }, { "ffs1mtbh.2m", "ffs1mtbl.2f" } },
    .rec_analog = 3,
    .pt_straight = 1, .npt = 4, .pt_rom = { { "ffs1pt0h.7a", "ffs1pt0l.7c" }, { "ffs1pt1h.5a", "ffs1pt1l.5c" }, { "ffs1pt2h.4a", "ffs1pt2l.4c" }, { "ffs1pt3h.3a", "ffs1pt3l.3c" } },
    .ccrl = "ffs1ccrl.7f", .ccrl_half = 1,        /* a 2 MB tile map (MAME textilemapl 0x200000), as Panic Park's */
    .ccrh = "ffs1ccrh.7e", .cg = { "ffs1cgll.4m", "ffs1cglm.4k", "ffs1cgum.4j", "ffs1cguu.4f" },
    .wave = { "ffs1wavel.2c", "ffs1waveh.2a" },
    .io_asca3 = 1,                                /* the JVS board an ASCA-3 (MAME namco_asca_3a_device), Motocross Go!'s */
    .asca_in = f2_asca_in, .mem_read = f2_read, .mem_write = f2_write,
    .pal_state46 = 2,                             /* each horse's coat palette from the C435 state 4.6 (s23_game.h) */
    .cmode1_over_text = 2,                        /* the runners list scrolls up BEHIND its header strip (models 15782.., colour mode 1; s23_game.h) */
    .normal_signed = 1,                           /* the light on every rounded surface (s23_game.h) */
    .blank_model = 0x80,                         /* no whip in the jockey's hand (s23_game.h) */
    .direct_prio = 2,                             /* the how-to-play panels behind their 3D riders (s23_game.h) */
    .uv_edge = 1,                                 /* the night sky without the next texel at its tiles' seam (a line down the sky) */
    .vblank_inputs = f2_vblank,
    .input = &f2_input, .menu_pages = f2_menu_pages,
    .link = &f2_link_ops,                         /* the cabinet link: the GMEN boards' 1394 bus between PCs (src/f2_link.c) */
};

/* RECOMP ACHIEVEMENTS (docs/achievements-checklist.md; the list: packaging/achievements/finfurl2.json) */
#include "s23_ach.h"
#include "../../engine/eng_lamps.h"
static void ach_frame(void)   /* 0x167364 the screen (7 choosing, 9 / 8 the race's card, 6 the race -- so only after a choice --, 0xA results), 0x238EE0 the position, from 1 */
{
    static int chosen, riding; const int st = (int)s23_a16(0x167364), pos = (int)s23_a16(0x238EE0);
    if (st == 7) { chosen = 1; riding = 0; }
    if (chosen && st == 6 && !riding) { riding = 1; rl_ach_event("race_start"); rl_ach_presence("Riding a race"); }
    eng_leader(riding, pos);
    if (riding && st == 0xA) {
        rl_ach_event("finish"); if (pos >= 1 && pos <= 3) rl_ach_event("top3"); if (pos == 1) rl_ach_event("win");
        rl_ach_presence("Between races"); chosen = riding = 0;
    }
}
const s23_ach_t s23_ach = { "finfurl2", ach_frame };
