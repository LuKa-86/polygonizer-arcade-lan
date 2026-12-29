/* eng_ffb.c -- see eng_ffb.h */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "eng_ffb.h"

static SDL_Haptic *haptic;
static int effect = -1;
static SDL_JoystickID dev = -1;                 /* the device last tried, so a wheel without FFB is not retried every frame */
static int applied;
static Uint8 dirtype = SDL_HAPTIC_CARTESIAN;    /* the direction encoding the device took (eng_ffb_device) */
static unsigned query;                          /* SDL_HapticQuery of the open device */
static bool restart_on = true, log_on;            /* eng_ffb_set_restart / eng_ffb_set_log (GitHub #73) */
static struct { int lo, hi, sent, upd_fail, run_fail, restarts, st_play, st_stop, st_err; } lg;   /* the log's second */
static unsigned calls, fails;                   /* eng_ffb_force_f calls (one a frame): the keep-alive's clock; update failures in a row */

int eng_ffb_decode(uint8_t b)
{
    int r = 0;                                  /* bits 2-7, bit order reversed */
    for (int i = 0; i < 6; i++) if (b >> (2 + i) & 1) r |= 1 << (5 - i);
    if (r == 0) return 0;                       /* 63: never sent (Dirt Dash stops at 62, Rave Racer at 60) -- RAM not written yet */
    return (b & 2) ? r - 63 : 63 - r;
}

/* SDL's direction is where a force comes FROM: along +x a positive level pushes toward the axis' negative end. The steering-axis
 * encoding is the same direction (SDL's Linux backend turns both into 0x4000), but on Windows it makes a ONE-axis DirectInput
 * effect, where a Cartesian one spans every force-feedback axis the device reports -- which a wheel with one motor may refuse
 * (a Fanatec DD base: steering and buttons fine, no force). CannonBall picks the encodings the same way. */
static SDL_HapticEffect constant(int level)
{
    SDL_HapticEffect e;
    memset(&e, 0, sizeof e);
    e.type = SDL_HAPTIC_CONSTANT;
    e.constant.direction.type = dirtype;
    e.constant.direction.dir[0] = 1;
    e.constant.length = SDL_HAPTIC_INFINITY;
    e.constant.level = (Sint16)level;
    return e;
}

static void release(void)
{
    if (haptic && effect >= 0) {                /* a wheel left holding the last force would keep pushing after we are gone */
        SDL_HapticStopEffect(haptic, effect);
        SDL_HapticDestroyEffect(haptic, effect);
    }
    if (haptic) SDL_HapticClose(haptic);
    haptic = NULL; effect = -1;
}

static Uint32 tried = 0;                        /* the candidate set that failed last (eng_ffb_device_from), 0 = none */

void eng_ffb_close(void) { release(); dev = -1; tried = 0; }

void eng_ffb_start(void)
{
    if (!SDL_WasInit(SDL_INIT_HAPTIC) && SDL_InitSubSystem(SDL_INIT_HAPTIC) != 0)
        fprintf(stderr, "[FFB] SDL haptic: %s\n", SDL_GetError());
}

bool eng_ffb_capable(SDL_Joystick *js)
{
    if (!js) return false;
    if (!SDL_WasInit(SDL_INIT_HAPTIC) && SDL_InitSubSystem(SDL_INIT_HAPTIC) != 0) return false;
    return SDL_JoystickIsHaptic(js) == 1;
}

void eng_ffb_forget(SDL_JoystickID id) { if (id == dev) eng_ffb_close(); }

bool eng_ffb_device(SDL_Joystick *js)
{
    const SDL_JoystickID id = js ? SDL_JoystickInstanceID(js) : -1;
    if (id == dev) return effect >= 0;
    release();
    dev = id;
    if (!js) return false;
    if (SDL_JoystickGetType(js) == SDL_JOYSTICK_TYPE_GAMECONTROLLER) return false;   /* a game pad is never the wheel: it rumbles (eng_ffb_pad) --
                                                     * one that took the constant force shook all the time (Dirt Dash, 2026-12-17) */
    if (!SDL_WasInit(SDL_INIT_HAPTIC) && SDL_InitSubSystem(SDL_INIT_HAPTIC) != 0) {
        fprintf(stderr, "[FFB] SDL haptic: %s\n", SDL_GetError());
        return false;
    }
    const char *name = SDL_JoystickName(js) ? SDL_JoystickName(js) : "joystick";
    const bool wheel = SDL_JoystickGetType(js) == SDL_JOYSTICK_TYPE_WHEEL;
    if (!(haptic = SDL_HapticOpenFromJoystick(js))) {
        fprintf(stderr, "[FFB] %s: no force feedback\n", name);
        return false;
    }
    const unsigned q = query = SDL_HapticQuery(haptic);
    if (!(q & SDL_HAPTIC_CONSTANT)) {
        fprintf(stderr, "[FFB] %s: no constant force\n", name);
        release();
        return false;
    }
    if (q & SDL_HAPTIC_AUTOCENTER) SDL_HapticSetAutocenter(haptic, 0);        /* the motor is the only force, as in the cabinet */
    if (q & SDL_HAPTIC_GAIN) SDL_HapticSetGain(haptic, 100);
    /* a wheel tries the steering axis first, anything else the Cartesian x axis first; each falls back to the other */
    const Uint8 order[2] = { wheel ? SDL_HAPTIC_STEERING_AXIS : SDL_HAPTIC_CARTESIAN,
                             wheel ? SDL_HAPTIC_CARTESIAN : SDL_HAPTIC_STEERING_AXIS };
    for (int i = 0; i < 2 && effect < 0; i++) {
        dirtype = order[i];
        SDL_HapticEffect e = constant(0);
        effect = SDL_HapticNewEffect(haptic, &e);
        if (effect >= 0 && SDL_HapticRunEffect(haptic, effect, 1) != 0) { SDL_HapticDestroyEffect(haptic, effect); effect = -1; }
    }
    if (effect < 0) { fprintf(stderr, "[FFB] %s: %s\n", name, SDL_GetError()); release(); return false; }
    applied = 0; calls = fails = 0;
    memset(&lg, 0, sizeof lg);
    if (log_on) {
        SDL_version v; SDL_GetVersion(&v);
        fprintf(stderr, "[FFB] log: %s, SDL %d.%d.%d (%s), %d haptic axes, query %08X (status %s, gain %s, autocentre %s), %s direction, "
                "keep-alive restart %s\n", name, v.major, v.minor, v.patch, SDL_GetPlatform(),
                SDL_HapticNumAxes(haptic), q, q & SDL_HAPTIC_STATUS ? "yes" : "no", q & SDL_HAPTIC_GAIN ? "yes" : "no",
                q & SDL_HAPTIC_AUTOCENTER ? "yes" : "no", dirtype == SDL_HAPTIC_STEERING_AXIS ? "steering-axis" : "cartesian",
                restart_on ? "ON" : "OFF");
    }
    static bool at_exit;
    if (!at_exit) { atexit(eng_ffb_close); at_exit = true; }      /* every way out that ends in exit() */
    fprintf(stderr, "[FFB] %s drives the wheel motor\n", name);
    return true;
}

/* THE WHEELS SET UP IN THE LAUNCHER (Settings > Controllers) reach a game as game controllers, not as a raw steering binding: with no such binding, they are
 * the candidates for eng_ffb_device_from. Pads are left out (they rumble). */
int eng_ffb_wheels(SDL_Joystick **out, int max)
{
    int n = 0;
    for (int i = 0; i < SDL_NumJoysticks() && n < max; i++) {
        SDL_GameController *gc = SDL_IsGameController(i) ? SDL_GameControllerFromInstanceID(SDL_JoystickGetDeviceInstanceID(i)) : NULL;
        if (gc && SDL_JoystickGetType(SDL_GameControllerGetJoystick(gc)) == SDL_JOYSTICK_TYPE_WHEEL) out[n++] = SDL_GameControllerGetJoystick(gc);
    }
    return n;
}

bool eng_ffb_device_from(SDL_Joystick *const *js, int n)
{
    if (n <= 0) { eng_ffb_device(NULL); tried = 0; return false; }
    Uint32 key = 2166136261u;                    /* the set, in order */
    for (int i = 0; i < n; i++) {
        const SDL_JoystickID id = SDL_JoystickInstanceID(js[i]);
        if (effect >= 0 && id == dev) return true;         /* already driving one of them */
        key = (key ^ (Uint32)(id + 1)) * 16777619u;
    }
    if (key == tried) return false;
    tried = key;
    for (int i = 0; i < n; i++) {
        dev = -2;                                /* force an attempt even if this device was tried alone before */
        if (eng_ffb_device(js[i])) { tried = 0; return true; }
    }
    return false;
}

void eng_ffb_force(int motor, int strength, bool reverse) { eng_ffb_force_f(motor / 63.0, strength, reverse); }

void eng_ffb_force_f(double f, int strength, bool reverse)
{
    if (effect < 0) return;
    /* a negative command pushes toward the higher A-D side: the axis' positive end unless reversed */
    if (f > 1.0) f = 1.0;
    if (f < -1.0) f = -1.0;
    int level = (int)(f * 32767.0 * strength / 100.0);
    if (reverse) level = -level;
    /* KEEP-ALIVE (GitHub #73: a direct-drive base lost its force within ~20 s, or at full lock, and never got it back). The force used
     * to be sent only when it CHANGED, so an effect the driver or the wheel stopped -- DirectInput when the window loses focus and is
     * re-acquired, a base's own safety cut-out -- stayed stopped. Every 30 calls (0.5 s) the effect is checked: restarted if the device
     * reports it stopped, or simply re-sent and re-run once a second where it cannot report; an update that fails recreates the effect.
     * 0.10.3 (#73 again, 0.9.5 did not help a Simagic base, and nothing failed in its log): with eng_ffb_set_restart (the default) it is
     * re-sent and re-run once a second whatever the device reports -- a base whose own protection cut the motor may still say "playing".
     * eng_ffb_set_log: one [FFB] line a second, so a drop in a player's log shows which side let go. */
    calls++;
    if (log_on) {
        if (level < lg.lo) lg.lo = level;
        if (level > lg.hi) lg.hi = level;
    }
    bool resend = false;
    if (calls % 30 == 0) {
        if (query & SDL_HAPTIC_STATUS) {
            const int st = SDL_HapticGetEffectStatus(haptic, effect);
            if (st == 0) resend = true;
            if (st > 0) lg.st_play++; else if (st == 0) lg.st_stop++; else lg.st_err++;
        }
        else if (calls % 60 == 0) resend = true;
        if (restart_on && calls % 60 == 0) resend = true;   /* even while the device says it is playing (GitHub #73) */
    }
    if (log_on && calls % 60 == 0) {
        char st[64];
        if (query & SDL_HAPTIC_STATUS) snprintf(st, sizeof st, "playing %d stopped %d error %d", lg.st_play, lg.st_stop, lg.st_err);
        else snprintf(st, sizeof st, "not reported by the device");
        fprintf(stderr, "[FFB] level %d..%d (now %d), sent %d, status %s, update fails %d, restarts %d (run fails %d)\n",
                lg.lo, lg.hi, level, lg.sent, st, lg.upd_fail, lg.restarts, lg.run_fail);
        if (lg.upd_fail || lg.run_fail) fprintf(stderr, "[FFB]   last SDL error: %s\n", SDL_GetError());
        memset(&lg, 0, sizeof lg);
        lg.lo = lg.hi = level;
    }
    if (level == applied && !resend) return;
    SDL_HapticEffect e = constant(level);
    if (SDL_HapticUpdateEffect(haptic, effect, &e) == 0) {
        applied = level; fails = 0; lg.sent++;
        if (resend) { lg.restarts++; if (SDL_HapticRunEffect(haptic, effect, 1) != 0) lg.run_fail++; }
        return;
    }
    lg.upd_fail++;
    if (++fails >= 30) {                                    /* half a second of failures: a new effect (the old one may be gone with the device's state) */
        fails = 0;
        SDL_HapticDestroyEffect(haptic, effect);
        effect = SDL_HapticNewEffect(haptic, &e);
        if (effect >= 0 && SDL_HapticRunEffect(haptic, effect, 1) == 0) { applied = level; fprintf(stderr, "[FFB] effect recreated\n"); }
        else { if (effect >= 0) SDL_HapticDestroyEffect(haptic, effect); effect = -1; dev = -1; fprintf(stderr, "[FFB] effect lost: %s (will retry the device)\n", SDL_GetError()); }
    }
}

void eng_ffb_set_restart(bool on) { restart_on = on; }
bool eng_ffb_restart(void) { return restart_on; }
void eng_ffb_set_log(bool on) { log_on = on; }
bool eng_ffb_log(void) { return log_on; }
/* NO FORCE-FEEDBACK WHEEL: the wheel force the game sends, felt on every open game pad instead. A pad has no motor to turn the
 * steering, so what it gives is the force's CHANGES -- kerbs, bumps, crashes, a slide catching -- as jolts that fade; a held force
 * (a car leaning in a long bend) and small changes give nothing. strength: the Force feedback row (0 = off, for the wheel and the pad alike). */
/* PAD RUMBLE "CRASHES AND LANDINGS": the motor's force cannot tell them from the rest -- on a rough stage of Dirt Dash the road alone jolts it as a
 * wall does, in Rave Racer a flick of the stick does -- so they come from the car itself, once a game frame. Measured on recorded and scripted
 * drives of all six games, 2026-12-28: braking takes 5 off the speed in a frame (Ace Driver 8), a wall 10 and more; a jump falls faster
 * every frame (32 of them in Rave Racer) and then stops within three */
static int pad_mode;                                          /* 0 = everything, 1 = crashes and landings only (the row "Pad rumble") */
static double crash;
static int crash_left;
void eng_crash_kick(int frames)                               /* once a game frame: frames > 0 starts a knock that long (0: the last one fades on) */
{
    static unsigned n; n++;
    if (frames > crash_left) crash_left = frames; else if (crash_left) crash_left--;
    crash = !crash_left ? 0 : (crash_left >> 1 & 1 ? 0.9 : -0.9) * crash_left / 12.0;
    static int lg = -1; if (lg < 0) lg = getenv("ENG_CRASHLOG") != NULL;     /* tests */
    if (lg && frames) fprintf(stderr, "[CRASH] f%u knock %d\n", n, frames);
}
/* Dirt Dash and the two Ace Drivers keep the knocks themselves: wall / car = which side a wall / another car pushes from (0 = none; the game's wheel kicks start from them),
 * fly = off the ground. A side swipe costs 1 to 8 of speed, so the speed alone misses it. Seen on scripted drives, 2026-12-28 */
void eng_crash_signals(bool racing, int speed, int wall, int car, bool fly)
{
    static int was_wall, was_car, air, was_speed; int k = 0;
    if (air && air < 300) racing = true;                          /* a jump begun in a race ends in it: in the air, steering straight, the motor has no force to give,
                                                                   * which reads as "no race" (Dirt Dash) -- the jump was forgotten and its landing never felt */
    if (racing && ((wall && !was_wall) || was_speed - speed >= 9)) k = 12;
    else if (racing && car && !was_car) k = 9;
    else if (racing && !fly && air >= 6) k = air >= 48 ? 28 : 16 + air / 4;   /* a landing: 0.3 to 0.5 s, by the time in the air (8 frames were over before a pad's
                                                                          * motor was up to speed: "it doesn't register jumps") */
    else if (racing && fly && air == 5) k = 6;                            /* the take-off, once it is a jump and not a bump */
    eng_crash_kick(k);
    air = racing && fly ? air + 1 : 0; was_wall = wall; was_car = car; was_speed = speed;
}
void eng_crash_frame(bool racing, int speed, int height)
{
    static int was_speed, was_h, air, since, first, peak; static unsigned n; n++;
    const int fall = was_h - height;
    static int was_fall;
    if (racing && fall > 0 && fall >= was_fall && !since) { if (!air++) first = fall; peak = fall; }
    else if (racing && air >= 16 && since < 3) since++;
    else air = since = 0;
    const bool hit = racing && was_speed - speed >= 9, land = racing && since && peak >= first * 4 && fall * 5 < peak * 4;   /* (a steady slope is no jump) */
    eng_crash_kick(hit ? 12 : land ? 20 : 0);
    if (land) air = since = 0;
    static int lg = -1; if (lg < 0) lg = getenv("ENG_CRASHLOG") != NULL;     /* tests */
    if (lg && (hit || land)) fprintf(stderr, "[CRASH] f%u %s, speed %d to %d, fall %d to %d\n", n, hit ? "hit" : "landing", was_speed, speed, peak, fall);
    was_speed = speed; was_h = height; was_fall = fall;
}
void eng_ffb_set_pad_mode(int m) { pad_mode = m == 1; }
int eng_ffb_pad_mode(void) { return pad_mode; }
const char *eng_ffb_pad_mode_name(void) { return pad_mode ? "Crashes and landings" : "Everything"; }
void eng_ffb_pad(double f, int strength)
{
    static double prev, jolt;
    static Uint16 last_lo, last_hi;
    static unsigned frames;
    if (pad_mode) f = crash;
    if (f > 1) f = 1;
    if (f < -1) f = -1;
    const double d = f > prev ? f - prev : prev - f;
    prev = f;
    jolt *= 0.8;                                              /* a jolt fades over about a fifth of a second */
    { static int lg = -1; if (lg < 0) lg = getenv("ENG_PADLOG") != NULL; if (lg) fprintf(stderr, "[PADF] %+.3f step %.3f jolt %.2f\n", f, d, jolt); }   /* tests */
    if (d > 0.03 && (d - 0.03) * 4 > jolt) jolt = (d - 0.03) * 4;   /* (past a small step; ~a quarter of the full force in a frame = a full jolt) */
    if (jolt > 1) jolt = 1;
    const double k = (strength < 0 ? 0 : strength > 100 ? 100 : strength) / 100.0;
    double lo = jolt * k, hi = jolt * 0.6 * k;
    if (lo > 1) lo = 1;
    const Uint16 L = (Uint16)(lo * 65535), H = (Uint16)(hi * 65535);
    frames++;
    if (L == last_lo && H == last_hi && (L + H == 0 || frames % 6)) return;   /* changed, or renewed every 6 frames while it runs */
    last_lo = L; last_hi = H;
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        SDL_GameController *gc = SDL_GameControllerFromInstanceID(SDL_JoystickGetDeviceInstanceID(i));
        if (gc) SDL_GameControllerRumble(gc, L, H, 150);      /* (150 ms: stops by itself when the game stops sending, e.g. paused) */
    }
}
