/* eng_stick.h -- THE STICKS OF A GAME CONTROLLER, for every game and the launcher (header only).
 *
 *   - centring: where each stick rests, measured with "Centre the sticks" (a game's Controls page, or the launcher's Settings >
 *     Controllers). A worn stick that rests off its middle then no longer steers, flies or aims by itself.
 *   - a deadzone for every game, on top of each game's own (off unless chosen).
 *   - eng_pad_nav(): a stick as a D-pad in a menu, one step a push. It takes the stick's MAIN direction only (a push down that leans
 *     left is no Left, which clears a binding), and after eng_pad_nav_wait() nothing until the stick has been let go (the push that
 *     has just been bound to "Stick left" is not also the menu's Left: seen in a player's log, bound and cleared six times).
 *
 * Kept in pads.cfg beside the launcher, read by every game: deadzone=<percent>, centre=<guid>,<lx>,<ly>,<rx>,<ry>. A game outside the
 * package keeps its own beside it. After this header SDL_GameControllerGetAxis() is the corrected stick. */
#ifndef ENG_STICK_H
#define ENG_STICK_H
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <SDL2/SDL.h>

#ifdef _WIN32
#define ENG_PAD_ONE __attribute__((selectany))           /* one copy in the program, however many files include this */
#else
#define ENG_PAD_ONE __attribute__((weak))
#endif
#define ENG_PAD_MAX 16
#define ENG_PAD_LIMIT 11000                              /* a stick further out than a third is being held, not resting */
typedef struct {
    int loaded, dz, n;
    struct { char guid[40]; int c[4]; } e[ENG_PAD_MAX];   /* (two pads of one model share a line: their GUIDs are the same) */
    const char *path;                                    /* set by the launcher, which is not in a game's folder */
    char say[64]; Uint32 say_until;
} eng_pad_t;
ENG_PAD_ONE eng_pad_t g_eng_pad = { 0 };

static inline const char *eng_pad_path(void)
{
    struct stat st;
    if (g_eng_pad.path) return g_eng_pad.path;
    return !stat("../../games", &st) && (st.st_mode & S_IFMT) == S_IFDIR ? "../../pads.cfg" : "pads.cfg";
}
static inline void eng_pad_load(bool again)
{
    eng_pad_t *p = &g_eng_pad; char b[160];
    if (p->loaded && !again) return;
    p->loaded = 1; p->n = 0; p->dz = 0;
    FILE *f = fopen(eng_pad_path(), "r");
    if (!f) return;
    while (fgets(b, sizeof b, f)) {
        int c[4]; char g[40];
        if (sscanf(b, "deadzone=%d", &c[0]) == 1) p->dz = c[0] < 0 ? 0 : c[0] > 40 ? 40 : c[0];
        else if (p->n < ENG_PAD_MAX && sscanf(b, "centre=%39[0-9a-fA-F],%d,%d,%d,%d", g, &c[0], &c[1], &c[2], &c[3]) == 5) {
            for (int i = 0; i < 4; i++) p->e[p->n].c[i] = c[i] < -ENG_PAD_LIMIT ? -ENG_PAD_LIMIT : c[i] > ENG_PAD_LIMIT ? ENG_PAD_LIMIT : c[i];
            memcpy(p->e[p->n++].guid, g, sizeof g);
        }
    }
    fclose(f);
}
static inline bool eng_pad_save(void)
{
    const eng_pad_t *p = &g_eng_pad;
    FILE *f = fopen(eng_pad_path(), "w");
    if (!f) { fprintf(stderr, "[PAD] cannot write %s\n", eng_pad_path()); return false; }
    fprintf(f, "deadzone=%d\n", p->dz);
    for (int i = 0; i < p->n; i++) fprintf(f, "centre=%s,%d,%d,%d,%d\n", p->e[i].guid, p->e[i].c[0], p->e[i].c[1], p->e[i].c[2], p->e[i].c[3]);
    return fclose(f) == 0;
}
static inline int eng_pad_find(SDL_GameController *gc, char guid[40])
{
    SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(SDL_GameControllerGetJoystick(gc)), guid, 40);
    for (int i = 0; i < g_eng_pad.n; i++) if (!strcmp(g_eng_pad.e[i].guid, guid)) return i;
    return -1;
}
/* v as read, c where the stick rests, dz percent: -32768..32767 with the full travel kept on both sides */
static inline int eng_pad_fix(int v, int c, int dz)
{
    double t = v >= c ? (v - c) / (double)(32767 - c) : (v - c) / (double)(32768 + c);      /* -1..1 */
    const double z = dz / 100.0, m = t < 0 ? -t : t;
    if (m <= z) return 0;
    t = (t < 0 ? -1 : 1) * (m - z) / (1 - z);
    return t < 0 ? (int)(t * 32768 - 0.5) : (int)(t * 32767 + 0.5);
}
static inline Sint16 eng_pad_axis(SDL_GameController *gc, SDL_GameControllerAxis a)
{
    const int v = (SDL_GameControllerGetAxis)(gc, a); char g[40];
    if (!gc || a < SDL_CONTROLLER_AXIS_LEFTX || a > SDL_CONTROLLER_AXIS_RIGHTY) return (Sint16)v;      /* (a trigger rests at its end) */
    eng_pad_load(false);
    if (!g_eng_pad.n && !g_eng_pad.dz) return (Sint16)v;
    const int i = g_eng_pad.n ? eng_pad_find(gc, g) : -1;
    if (i < 0 && !g_eng_pad.dz) return (Sint16)v;
    return (Sint16)eng_pad_fix(v, i < 0 ? 0 : g_eng_pad.e[i].c[a], g_eng_pad.dz);
}
/* an axis bound as a RAW axis: the same correction when it is a game controller's stick, else as read */
static inline int eng_pad_raw(SDL_Joystick *js, int axis, int v)
{
    SDL_GameController *gc = SDL_GameControllerFromInstanceID(SDL_JoystickInstanceID(js)); char g[40];
    if (!gc) return v;
    eng_pad_load(false);
    if (!g_eng_pad.n && !g_eng_pad.dz) return v;
    for (int a = 0; a < 4; a++) {
        const SDL_GameControllerButtonBind b = SDL_GameControllerGetBindForAxis(gc, (SDL_GameControllerAxis)a);
        if (b.bindType != SDL_CONTROLLER_BINDTYPE_AXIS || b.value.axis != axis) continue;
        const int i = eng_pad_find(gc, g);
        return i < 0 && !g_eng_pad.dz ? v : eng_pad_fix(v, i < 0 ? 0 : g_eng_pad.e[i].c[a], g_eng_pad.dz);
    }
    return v;
}
static inline SDL_GameController *eng_pad_nth(int n)      /* the n-th controller this program has open */
{
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        SDL_GameController *gc = SDL_GameControllerFromInstanceID(SDL_JoystickGetDeviceInstanceID(i));
        if (gc && n-- == 0) return gc;
    }
    return NULL;
}
static inline void eng_pad_say(const char *t) { snprintf(g_eng_pad.say, sizeof g_eng_pad.say, "%s", t); g_eng_pad.say_until = SDL_GetTicks() + 5000; }
/* where every open controller's sticks rest now: a third of a second's average. The sticks must be let go. */
static inline bool eng_pad_centre(void)
{
    long sum[8][4] = { { 0 } }; int worst = 0, npad = 0;
    for (int k = 0; k < 32; k++) {
        SDL_GameControllerUpdate();
        for (npad = 0; npad < 8; npad++) {
            SDL_GameController *gc = eng_pad_nth(npad); if (!gc) break;
            for (int a = 0; a < 4; a++) { const int v = (SDL_GameControllerGetAxis)(gc, (SDL_GameControllerAxis)a); sum[npad][a] += v; if (abs(v) > worst) worst = abs(v); }
        }
        SDL_Delay(10);
    }
    if (!npad) { eng_pad_say("No controller found"); return false; }
    if (worst > ENG_PAD_LIMIT) { eng_pad_say("Let go of both sticks, then try again"); return false; }
    eng_pad_load(true);                                   /* another game may have written it since */
    for (int k = 0; k < npad; k++) {
        char g[40]; int i = eng_pad_find(eng_pad_nth(k), g);
        if (i < 0) { if (g_eng_pad.n == ENG_PAD_MAX) { memmove(&g_eng_pad.e[0], &g_eng_pad.e[1], sizeof g_eng_pad.e - sizeof g_eng_pad.e[0]); g_eng_pad.n--; } i = g_eng_pad.n++; }
        snprintf(g_eng_pad.e[i].guid, sizeof g_eng_pad.e[i].guid, "%s", g);
        for (int a = 0; a < 4; a++) g_eng_pad.e[i].c[a] = (int)(sum[k][a] / 32);
        fprintf(stderr, "[PAD] %s centred: rested at %d %d, %d %d\n", SDL_GameControllerName(eng_pad_nth(k)), g_eng_pad.e[i].c[0], g_eng_pad.e[i].c[1], g_eng_pad.e[i].c[2], g_eng_pad.e[i].c[3]);
    }
    eng_pad_say(eng_pad_save() ? "Centred" : "Centred, but it could not be saved");
    return true;
}
static inline void eng_pad_uncentre(void) { eng_pad_load(true); g_eng_pad.n = 0; eng_pad_save(); eng_pad_say("Back to the controller's own centre"); }

/* ---- two rows for a Controls page --------------------------------------------------------- */
static inline int eng_pad_rows(void) { return 2; }
static inline void eng_pad_text(int r, char *l, size_t ln, char *v, size_t vn)
{
    eng_pad_load(false);
    if (r == 1) { snprintf(l, ln, "Deadzone, all games"); if (g_eng_pad.dz) snprintf(v, vn, "%d%%", g_eng_pad.dz); else snprintf(v, vn, "Each game's own"); return; }
    snprintf(l, ln, "Centre the sticks");
    if (g_eng_pad.say[0] && !SDL_TICKS_PASSED(SDL_GetTicks(), g_eng_pad.say_until)) { snprintf(v, vn, "%s", g_eng_pad.say); return; }
    if (!eng_pad_nth(0)) { snprintf(v, vn, "No controller"); return; }
    int off[2] = { 0, 0 };
    for (int k = 0; k < 8; k++) {
        SDL_GameController *gc = eng_pad_nth(k); if (!gc) break;
        for (int a = 0; a < 4; a++) { const int m = abs(eng_pad_axis(gc, (SDL_GameControllerAxis)a)) * 100 / 32767; if (m > off[a / 2]) off[a / 2] = m; }
    }
    snprintf(v, vn, "now: left %d%%, right %d%% off", off[0], off[1]);
}
static inline void eng_pad_change(int r, int dir)         /* dir 0 = Enter, -1 / +1 = Left / Right */
{
    if (r == 0) { if (dir < 0) eng_pad_uncentre(); else if (!dir) eng_pad_centre(); return; }
    eng_pad_load(true);
    int z = g_eng_pad.dz + (dir ? dir : 1) * 5;
    g_eng_pad.dz = z < 0 ? 40 : z > 40 ? 0 : z;
    eng_pad_save();
}

/* ---- a stick in a menu ------------------------------------------------------------------------------------------------------------ */
typedef struct { int v[2], held; bool wait; } eng_pad_nav_t;
static inline void eng_pad_nav_wait(eng_pad_nav_t *n) { n->wait = true; }
/* a step for this event: 0 none, 1 up, 2 down, 3 left, 4 right */
static inline int eng_pad_nav(eng_pad_nav_t *n, const SDL_Event *e)
{
    if (e->type != SDL_CONTROLLERAXISMOTION || e->caxis.axis > SDL_CONTROLLER_AXIS_LEFTY) return 0;
    const int ax = e->caxis.axis == SDL_CONTROLLER_AXIS_LEFTY; n->v[ax] = e->caxis.value;
    SDL_GameController *gc = SDL_GameControllerFromInstanceID(e->caxis.which);     /* the other axis as it is NOW: its own event may still be on its way */
    if (gc) n->v[!ax] = (SDL_GameControllerGetAxis)(gc, ax ? SDL_CONTROLLER_AXIS_LEFTX : SDL_CONTROLLER_AXIS_LEFTY);
    const int m = abs(n->v[ax]), o = abs(n->v[!ax]);
    if (m < 12000 && o < 12000) { n->held = 0; n->wait = false; return 0; }
    if (n->wait || n->held || m <= 20000 || m <= o) return 0;
    n->held = 1;
    return ax ? (n->v[ax] < 0 ? 1 : 2) : (n->v[ax] < 0 ? 3 : 4);
}
#define SDL_GameControllerGetAxis(gc, a) eng_pad_axis(gc, a)
#endif
