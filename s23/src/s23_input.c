/*
 * s23_input.c -- Time Crisis 2's cabinet on a keyboard, mouse, absolute-mouse light gun and pads: the copied input module (src/eng/ss22_input.c,
 * Time Crisis 1's light-gun support with it: the pointer / either stick / the arrow keys aim, the screen edge, R or a side button is
 * off-screen = reload, trigger and pedal on keys, mouse buttons and pad buttons, all rebindable on the menu's Controls page, the gun border
 * F8, the pad's rumble for the recoil) with the controls MAME's timecrs2 and crszone ports share (JVS_PLAYER1 trigger / pedal / the operator's
 * user service up/down/enter, JVS_SYSTEM test, coin); the gun's range is the game's (include/s23_game.h: TC2 X 91..824 Y 38..285, Crisis Zone
 * X 0x40..0x33F Y 0x20..0xFF). Crisis Zone uses this file unchanged: same keys, mouse / absolute-mouse guns, pads, recoil.
 * What the cabinet reads goes through the I/O board (the H8/3334 JVS program, to be translated): s23_inputs holds it until then.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <SDL2/SDL.h>
#include "../../engine/eng_stick.h"
#include "eng/ss22_input.h"
#include "eng/ss22_board.h"
#include "eng/eng_cfg.h"

uint16_t g_ss22_gun_x, g_ss22_gun_y;           /* the game's port range (include/s23_game.h): centred at start-up below */
__attribute__((constructor)) static void gun_centre(void) { g_ss22_gun_x = (uint16_t)(S23_GUN_X0 + S23_GUN_XW / 2); g_ss22_gun_y = (uint16_t)(S23_GUN_Y0 + S23_GUN_YH / 2); }
bool     g_ss22_gun_off;
uint32_t g_ss22_wram_watch_off = ~0u;
void (*g_ss22_wram_watch)(uint32_t v, int size);

#define IN_COIN      0x0001
#define IN_SERVICE   0x0004
#define IN_TEST      0x0008
#define IN_TRIGGER   0x0010
#define IN_PEDAL     0x0020
#define IN_USR_UP    0x0040
#define IN_USR_DOWN  0x0080
#define IN_USR_ENTER 0x0100
#define IN_START     0x0200                   /* Angler King's START SW = the cast (src/s23_h8.c io_reply_byte); ENTER SW = the menus' button */
static const ss22_action actions[] = {
    { "Insert coin",   "coin",    SDL_SCANCODE_5,     SDL_SCANCODE_6,       IN_COIN,      0, SS22_PAD(SDL_CONTROLLER_BUTTON_BACK) },
    { "Gun trigger",   "trigger", SDL_SCANCODE_SPACE, SDL_SCANCODE_RETURN,  IN_TRIGGER,   0, SS22_PAD(SDL_CONTROLLER_BUTTON_A) | SS22_PAD(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER), SDL_BUTTON_LMASK },
    { "Foot pedal",    "pedal",   SDL_SCANCODE_Z,     SDL_SCANCODE_X,       IN_PEDAL,     0, SS22_PAD(SDL_CONTROLLER_BUTTON_B) | SS22_PAD(SDL_CONTROLLER_BUTTON_LEFTSHOULDER), SDL_BUTTON_RMASK | SDL_BUTTON_MMASK },
    { "Service",       "service", SDL_SCANCODE_9,     SDL_SCANCODE_UNKNOWN, IN_SERVICE,   0, 0 },
    { "Test",          "test",    SDL_SCANCODE_F2,    SDL_SCANCODE_UNKNOWN, IN_TEST,      0, 0 },
    { "Operator up",   "op_up",   SDL_SCANCODE_PAGEUP,   SDL_SCANCODE_UNKNOWN, IN_USR_UP,    0, 0 },
    { "Operator down", "op_down", SDL_SCANCODE_PAGEDOWN, SDL_SCANCODE_UNKNOWN, IN_USR_DOWN,  0, 0 },
    { "Operator enter","op_enter",SDL_SCANCODE_HOME,     SDL_SCANCODE_UNKNOWN, IN_USR_ENTER, 0, 0 },
};

uint16_t s23_inputs;                          /* the pressed IN_* bits, for the I/O board */
static void s23_send_inputs(uint16_t pressed, unsigned wheel, unsigned p1, unsigned p2) { (void)wheel; (void)p1; (void)p2; static int t = -1; if (t < 0) t = getenv("S23_PRESS") != NULL; if (!t) s23_inputs = pressed; }   /* (a test's script owns the buttons) */

/* ANGLER KING (s23_game.io_asca3: the FCA-1 = ASCA-3 board, src/s23_h8.c): the rod is AIMED like the gun (pointer, either stick, the arrow keys:
 * the gun's 0..1023 range becomes Rod Yaw / Rod Pitch, MAME 0x0100..0xFFFF; the arm follows the rod, its yaw reversed as MAME's port is), the
 * cast / confirm button is the gun's trigger, the REEL is a pedal axis (a held key ramps it, a pad trigger sets it) that winds the rotary
 * encoder by up to 16 counts a frame (MAME's dial: PORT_KEYDELTA 8). Up / Down select are the operator keys plus the pad's shoulders. */
extern uint16_t s23_analog_in[8];
static const ss22_action ak_actions[] = {
    { "Insert coin",   "coin",    SDL_SCANCODE_5,     SDL_SCANCODE_6,       IN_COIN,      0, SS22_PAD(SDL_CONTROLLER_BUTTON_BACK) },
    { "Cast / enter",  "trigger", SDL_SCANCODE_SPACE, SDL_SCANCODE_RETURN,  IN_TRIGGER | IN_START, 0, SS22_PAD(SDL_CONTROLLER_BUTTON_A) | SS22_PAD(SDL_CONTROLLER_BUTTON_START), SDL_BUTTON_LMASK },
    { "Reel",          "reel",    SDL_SCANCODE_R,     SDL_SCANCODE_LSHIFT,  0, SS22_AX_PEDAL1, SS22_PAD(SDL_CONTROLLER_BUTTON_B) },
    { "Select up",     "op_up",   SDL_SCANCODE_PAGEUP,   SDL_SCANCODE_W,    IN_USR_UP,    0, SS22_PAD(SDL_CONTROLLER_BUTTON_LEFTSHOULDER) },
    { "Select down",   "op_down", SDL_SCANCODE_PAGEDOWN, SDL_SCANCODE_S,    IN_USR_DOWN,  0, SS22_PAD(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) },
    { "Service",       "service", SDL_SCANCODE_9,     SDL_SCANCODE_UNKNOWN, IN_SERVICE,   0, 0 },
    { "Test",          "test",    SDL_SCANCODE_F2,    SDL_SCANCODE_UNKNOWN, IN_TEST,      0, 0 },
};
/* THE ROD AND ARM SENSORS (measured in the game's I/O TEST > SWITCH TEST, the same with any backup RAM): each is an angle on the A/D's 10 bits
 * that WRAPS (0x3FF -> 0x000), all four calibrated to read 0 at raw 0x02C. Rod: 63 units a count, yaw +-0x1A4F (+-107 counts), pitch
 * 0..0x3C71 (0..245); arm: 22.4 units a count, yaw +-0x0C16 (+-138), pitch 0..0x18E3 (0..284). A count ABOVE 0x02C turns the aim RIGHT and
 * tilts the rod FORWARD (the cast marker nearer the boat); pitch 0 = the rod raised. (MAME's 0x8000 "centre" is raw 0x200, far past the end
 * stops: the target select ran on its own and the aim flipped.) So: pointer x = yaw over the whole range, pointer y = pitch, top = raised. */
static uint16_t ak_angle(int counts) { return (uint16_t)(((0x02C + counts) & 0x3FF) << 6 | 0x20); }
static void ak_send_inputs(uint16_t pressed, unsigned wheel, unsigned reel, unsigned p2)
{
    (void)wheel; (void)p2;
    s23_inputs = pressed;
    const int x = g_ss22_gun_off ? 512 : g_ss22_gun_x, y = g_ss22_gun_off ? 512 : g_ss22_gun_y;   /* 0..1023 (ak_game.c's gun range) */
    s23_analog_in[2] = ak_angle((x - 512) * 107 / 512); s23_analog_in[3] = ak_angle(y * 245 / 1023);   /* Rod Yaw / Rod Pitch */
    s23_analog_in[0] = ak_angle((x - 512) * 138 / 512); s23_analog_in[1] = ak_angle(y * 284 / 1023);   /* Arm Yaw / Arm Pitch */
    void s23_reel_wind(int); s23_reel_wind((int)(reel / 4));            /* the reel: 0..64 -> 0..16 counts a frame (src/s23_h8.c) */
}
void s23_ak_replay_send(uint16_t pressed) { ak_send_inputs(pressed, 0, 0, 0); }   /* a headless replay (src/s23_main.c session_rec) */
const ss22_input_game ak_input_game = {
    ak_actions, (int)(sizeof ak_actions / sizeof *ak_actions),
    0x001, 0x3FF, 0x1FF, 12,
    { 64, 0 }, 8,
    { "Enter, then press the new key (Esc cancels)",
      "Mouse / arrow keys / either stick move the ROD (up = raise it); left button, Space or pad A = cast / enter. Hold R (or the pad's right trigger) to REEL",
      "Select: PageUp / PageDown or W / S, the pad's shoulders. 5 = coin, F2 = test" },
    ak_send_inputs,
    IN_TEST, IN_SERVICE,
    false,
    true,                                     /* the pointer aims the rod */
	.mounted_gun = true,                      /* (a rod, no light gun: no Gun shot flash / Gun border / recoil rows on the Controls page) */
};

/* MOTOCROSS GO! (s23_game.controls = S23_CTL_BIKE; the ASCA-3's JVS inputs as MAME's motoxgo ports): TWO AXES, as MAME's -- Bank
 * (JVS_ANALOG_INPUT4, AD_STICK_X: the lean that turns the bike) on the X axis (Left / Right or A / D, the left stick's X, the pad's
 * triggers, a raw wheel) and Steering (JVS 1, AD_STICK_Y: the handlebar) on the Y axis (Up / Down, the left stick's Y; up = 0x0000 as
 * MAME). Both reach the whole 0x0000..0xFFFF (the settings file's bike_lean / bike_steer, percent, default 100, narrow them). Until
 * 2026-11-30 one axis drove both, Bank to 30 % and Steering to 15 %: the player could not steer on his own nor lean all the way.
 * Pedal 1 the THROTTLE (JVS 2: 0x8000 rest .. 0xFFFF), pedal 2 the BRAKE (JVS 3: 0x8000 rest .. 0x0000). Start, View, Select Up / Down on
 * JVS_PLAYER1 (src/s23_h8.c asca3_switches). */
#define IN_VIEW      0x0200
static const ss22_action mx_actions[] = {
    { "Insert coin",   "coin",        SDL_SCANCODE_5,      SDL_SCANCODE_6,        IN_COIN,      0,                   SS22_PAD(SDL_CONTROLLER_BUTTON_BACK) },
    { "Start",         "start",       SDL_SCANCODE_1,      SDL_SCANCODE_RETURN,   IN_TRIGGER,   0,                   SS22_PAD(SDL_CONTROLLER_BUTTON_START) },
    { "View",          "view",        SDL_SCANCODE_V,      SDL_SCANCODE_C,        IN_VIEW,      0,                   SS22_PAD(SDL_CONTROLLER_BUTTON_Y) },
    { "Bank left",     "wheel_left",  SDL_SCANCODE_LEFT,   SDL_SCANCODE_A,        0,            SS22_AX_WHEEL_LEFT,  0 },
    { "Bank right",    "wheel_right", SDL_SCANCODE_RIGHT,  SDL_SCANCODE_D,        0,            SS22_AX_WHEEL_RIGHT, 0 },
    { "Steer up",      "steer_up",    SDL_SCANCODE_UP,     SDL_SCANCODE_UNKNOWN,  0,            SS22_AX_Y_UP,        0 },
    { "Steer down",    "steer_down",  SDL_SCANCODE_DOWN,   SDL_SCANCODE_UNKNOWN,  0,            SS22_AX_Y_DOWN,      0 },
    { "Throttle",      "gas",         SDL_SCANCODE_X,      SDL_SCANCODE_SPACE,    0,            SS22_AX_PEDAL1,      SS22_PAD(SDL_CONTROLLER_BUTTON_A) | SS22_PAD(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) },
    { "Brake",         "brake",       SDL_SCANCODE_Z,      SDL_SCANCODE_LSHIFT,   0,            SS22_AX_PEDAL2,      SS22_PAD(SDL_CONTROLLER_BUTTON_B) | SS22_PAD(SDL_CONTROLLER_BUTTON_LEFTSHOULDER) },
    { "Select up",     "op_up",       SDL_SCANCODE_PAGEUP,   SDL_SCANCODE_W,      IN_USR_UP,    0,                   SS22_PAD(SDL_CONTROLLER_BUTTON_DPAD_UP) },
    { "Select down",   "op_down",     SDL_SCANCODE_PAGEDOWN, SDL_SCANCODE_S,      IN_USR_DOWN,  0,                   SS22_PAD(SDL_CONTROLLER_BUTTON_DPAD_DOWN) },
    { "Service",       "service",     SDL_SCANCODE_9,      SDL_SCANCODE_UNKNOWN,  IN_SERVICE,   0,                   0 },
    { "Test",          "test",        SDL_SCANCODE_F2,     SDL_SCANCODE_UNKNOWN,  IN_TEST,      0,                   0 },
};
#define MX_PEDAL_MAX 64
/* an axis (0x001..0x3FF, centre 0x200) -> the JVS word: centre 0x8000, the ends 0x0000 / 0xFFFF at 100 % */
static uint16_t mx_axis(unsigned a, int pct)
{
    long v = 0x8000 + ((long)a - 0x200) * 0x8000 / 0x1FF * pct / 100;
    return (uint16_t)(v < 0 ? 0 : v > 0xFFFF ? 0xFFFF : v);
}
static void mx_send_inputs(uint16_t pressed, unsigned wheel, unsigned gas, unsigned brake)
{
    { extern int s23_rec_analog_replay; if (s23_rec_analog_replay) return; }   /* a replay rides from the recording (s23_main.c session_rec) */
    s23_inputs = pressed;
    static int lean = -1, steer;
    if (lean < 0) {
        lean = eng_cfg_int("bike_lean", 100); if (lean < 5) lean = 5; if (lean > 100) lean = 100;
        steer = eng_cfg_int("bike_steer", 100); if (steer < 5) steer = 5; if (steer > 100) steer = 100;
    }
    s23_analog_in[3] = mx_axis(wheel, lean);                                /* Bank: X, the lean that turns the bike */
    s23_analog_in[0] = mx_axis(g_ss22_axis_y, steer);                       /* Steering: Y, the handlebar (up = 0x0000) */
    { static int dbg = -1, n; if (dbg < 0) dbg = getenv("MX_INPUTLOG") != NULL;     /* MX_INPUTLOG=1: what the game is fed, and the pads, once a second */
      if (dbg && ++n % 60 == 0) {
          fprintf(stderr, "[MXIN] wheel %03X y %03X gas %2u brake %2u -> Steering %04X Bank %04X Throttle %04X Brake %04X buttons %04X", wheel, g_ss22_axis_y, gas, brake,
                  s23_analog_in[0], s23_analog_in[3], (unsigned)(0x8000 + gas * 0x7FFFu / MX_PEDAL_MAX), (unsigned)(0x8000 - brake * 0x8000u / MX_PEDAL_MAX), pressed);
          for (int j = 0; j < SDL_NumJoysticks(); j++) if (SDL_IsGameController(j)) { SDL_GameController *c = SDL_GameControllerFromInstanceID(SDL_JoystickGetDeviceInstanceID(j));
              if (c) fprintf(stderr, "  pad%d LX %d LY %d RX %d LT %d RT %d", j, SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTX), SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTY),
                             SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_RIGHTX), SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERLEFT), SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERRIGHT)); }
          fprintf(stderr, "\n"); } }
    s23_analog_in[1] = (uint16_t)(0x8000 + gas * 0x7FFFu / MX_PEDAL_MAX);   /* Throttle */
    s23_analog_in[2] = (uint16_t)(0x8000 - brake * 0x8000u / MX_PEDAL_MAX); /* Brake */
}
const ss22_input_game mx_input_game = {
    mx_actions, (int)(sizeof mx_actions / sizeof *mx_actions),
    0x001, 0x3FF, 0x1FF, 40,                 /* keys: centre to the end in 13 frames, MAME's PORT_KEYDELTA(2560) */
    { MX_PEDAL_MAX, MX_PEDAL_MAX }, 8,
    { "Enter, then press the new key (Esc cancels)",
      "Left / Right (A / D) = bank, Up / Down = steer; X or Space = throttle, Z or LShift = brake; 1 / Enter = start, V = view",
      "Pad: left stick X bank (LT / RT too), Y steer; A or RB throttle, B or LB brake, Start start, Y view, D-pad select. 5 = coin, F2 = test" },
    mx_send_inputs,
    IN_TEST, IN_SERVICE,
    true,                                     /* the handlebar motor (the AMC board's PPG, src/s23_amc.c) on a force-feedback wheel: Controls page */
    false,
    .triggers_steer = true,                   /* the pad's triggers LEAN the bike (the player's choice, 2026-11-29); throttle / brake on A / B */
    .stick_y_axis = true,                     /* Steering on the second axis: Up / Down, the left stick's Y */
    .pad_axis_buttons = true,               /* A = throttle, B = brake (its table's pad buttons) */
    .stick_turn = 1,                        /* Stick turn speed: Wheel-like (the cabinet steers with a wheel / handlebar) */
};

const ss22_input_game s23_input_game = {
    actions, (int)(sizeof actions / sizeof *actions),
    0x001, 0x3FF, 0x1FF, 12,
    { 0, 0 }, 0,
    { "Enter, then press the new key (Esc cancels)",
      "Mouse / absolute-mouse gun aims: left = trigger, right/middle = pedal; screen edge, R or side button = off-screen (reload). F8 = gun border",
      "Pad: either stick or the D-pad aims, A/RB trigger, B/LB pedal, Back coin. Arrow keys aim too; 5 = coin" },
    s23_send_inputs,
    IN_TEST, IN_SERVICE,
    false,                                    /* no steering motor */
    true,                                     /* the light gun */
};
