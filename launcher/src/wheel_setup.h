/* wheel_setup.h -- the launcher's Settings > Controllers: SET UP A WHEEL (or any stick, pedal set or encoder SDL does not know as a game controller) and the INPUT TEST.
 *
 * Every game already plays with a game controller, so a wheel is described to SDL as one: steering = the left stick, accelerator / brake = the triggers, and so
 * on. The player turns, presses and lets go as asked; the answers become one SDL mapping line in wheels.cfg beside the launcher, and every game gets
 * those lines through SDL_GAMECONTROLLERCONFIG, SDL's own variable (whatever was in it already, e.g. Steam's, stays first). The games need no change, and
 * their force feedback finds the wheel through eng_ffb_wheels. A device that was not set up here is left exactly as it was.
 * Included by launcher.c only. LAUNCHER_WHEELTEST=1: the whole thing against a pretend wheel (SDL's virtual joystick), then exit 0 / 1. */
#ifndef WHEEL_SETUP_H
#define WHEEL_SETUP_H
#define WS_MAX 8
static char ws_line[WS_MAX][700]; static int ws_n; static char ws_env0[4096]; static bool ws_loaded;
static void ws_path(char *p, size_t n) { snprintf(p, n, "%swheels.cfg", base); }
static void ws_apply(void)                            /* to SDL here and, by the environment, to every game started from now on */
{
    static char all[4096 + WS_MAX * 701]; snprintf(all, sizeof all, "%s", ws_env0);
    for (int i = 0; i < ws_n; i++) { SDL_GameControllerAddMapping(ws_line[i]); snprintf(all + strlen(all), sizeof all - strlen(all), "%s%s", *all ? "\n" : "", ws_line[i]); }
    put_env("SDL_GAMECONTROLLERCONFIG", all);
    for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_IsGameController(i) && !SDL_GameControllerFromInstanceID(SDL_JoystickGetDeviceInstanceID(i))) SDL_GameControllerOpen(i);
}
static void ws_load(void)                             /* once, after SDL_Init */
{
    if (ws_loaded) return;
    ws_loaded = true; const char *e = getenv("SDL_GAMECONTROLLERCONFIG"); snprintf(ws_env0, sizeof ws_env0, "%s", e ? e : "");
    char p[MAX_PATH], l[700]; ws_path(p, sizeof p); FILE *f = fopen(p, "r");
    while (f && ws_n < WS_MAX && fgets(l, sizeof l, f)) { l[strcspn(l, "\r\n")] = 0; if (strlen(l) > 40 && l[32] == ',' && *l != '#') snprintf(ws_line[ws_n++], sizeof ws_line[0], "%s", l); }
    if (f) fclose(f);
    if (ws_n) ws_apply();
}
static bool ws_save(void)
{
    char p[MAX_PATH]; ws_path(p, sizeof p); FILE *f = fopen(p, "w"); if (!f) return false;
    fprintf(f, "# wheels.cfg: the wheels set up in Settings > Controllers, one SDL game-controller mapping a line; delete a line (or the file) to undo it\n");
    for (int i = 0; i < ws_n; i++) fprintf(f, "%s\n", ws_line[i]);
    return fclose(f) == 0;
}
static int ws_find(int idx) { char g[40]; SDL_JoystickGetGUIDString(SDL_JoystickGetDeviceGUID(idx), g, sizeof g); for (int i = 0; i < ws_n; i++) if (!strncmp(ws_line[i], g, 32)) return i; return -1; }
/* the devices this page can set up: those SDL does not know, and those set up here before. The k-th one's index, or -1 */
static int ws_dev(int k) { for (int i = 0; i < SDL_NumJoysticks(); i++) if (!SDL_IsGameController(i) || ws_find(i) >= 0) { if (!k--) return i; } return -1; }
static int ws_ndev(void) { int n = 0; while (ws_dev(n) >= 0) n++; return n; }
static void ws_forget(void)                           /* every one: SDL forgets a mapping only when it starts again */
{
    ws_n = 0; ws_save(); put_env("SDL_GAMECONTROLLERCONFIG", ws_env0);
    SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER); SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER);
}

enum { WS_STEER, WS_PEDAL, WS_BUTTON };
static const struct { const char *ask, *key; int kind; } ws_step[] = {
    { "Turn the wheel all the way to the LEFT and hold it there", "leftx", WS_STEER },
    { "Press the ACCELERATOR right down and hold it", "righttrigger", WS_PEDAL },
    { "Press the BRAKE right down and hold it", "lefttrigger", WS_PEDAL },
    { "Press the button for START", "start", WS_BUTTON },
    { "Press the button for COIN", "back", WS_BUTTON },
    { "Press GEAR UP", "rightshoulder", WS_BUTTON },
    { "Press GEAR DOWN", "leftshoulder", WS_BUTTON },
    { "Press a button for A (yes, view)", "a", WS_BUTTON },
    { "Press a button for B (back)", "b", WS_BUTTON },
    { "Press a button for X", "x", WS_BUTTON },
    { "Press a button for Y", "y", WS_BUTTON },
};
#define WS_STEPS ((int)(sizeof ws_step / sizeof *ws_step))
static struct { SDL_Joystick *js; int idx, step, ph, ax, held, steer; Uint64 still; Sint16 last[16], rest[16]; Uint8 btn[128]; bool hat; char map[600], done[80]; } WS;   /* ph 0: let go; 1: do it; 2: let go again */
static bool ws_on(void) { return WS.js != NULL; }
static void ws_end(const char *say) { if (WS.js) SDL_JoystickClose(WS.js); WS.js = NULL; snprintf(WS.done, sizeof WS.done, "%s", say); }
static bool ws_begin(int k)
{
    const int i = ws_dev(k); if (i < 0) return false;
    memset(&WS, 0, sizeof WS); WS.idx = i; WS.steer = -1; WS.js = SDL_JoystickOpen(i); return WS.js != NULL;
}
static void ws_finish(void)
{
    if (!WS.map[0]) { ws_end("Nothing was set"); return; }
    const char *n0 = SDL_JoystickName(WS.js); char g[40], nm[64], dpad[80] = ""; snprintf(nm, sizeof nm, "%s", n0 ? n0 : "Wheel"); for (char *c = nm; *c; c++) if (*c == ',' || *c == ':') *c = ' ';
    SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(WS.js), g, sizeof g);
    if (SDL_JoystickNumHats(WS.js) > 0 && !WS.hat) snprintf(dpad, sizeof dpad, "dpup:h0.1,dpright:h0.2,dpdown:h0.4,dpleft:h0.8,");
    int at = -1; for (int i = 0; i < ws_n; i++) if (!strncmp(ws_line[i], g, 32)) at = i;
    if (at < 0) { if (ws_n == WS_MAX) { memmove(ws_line[0], ws_line[1], sizeof ws_line - sizeof ws_line[0]); ws_n--; } at = ws_n++; }
    snprintf(ws_line[at], sizeof ws_line[0], "%s,%s,%s%splatform:%s,", g, nm, WS.map, dpad, SDL_GetPlatform());
    const bool ok = ws_save(); logm("wheel set up: %s", ws_line[at]); ws_apply(); ws_end(ok ? "Set up. Every game now has it as a controller" : "Set up, but it could not be saved");
}
static void ws_next(const char *how)                  /* NULL: skipped */
{
    if (how) snprintf(WS.map + strlen(WS.map), sizeof WS.map - strlen(WS.map), "%s:%s,", ws_step[WS.step].key, how);
    WS.ph = 0; WS.still = 0; if (++WS.step == WS_STEPS) ws_finish();
}
static void ws_poll(Uint64 now)                       /* every frame while it is on */
{
    if (!WS.js) return;
    if (!SDL_JoystickGetAttached(WS.js)) { ws_end("The wheel was unplugged"); return; }
    SDL_JoystickUpdate();
    const int na = SDL_min(SDL_JoystickNumAxes(WS.js), 16), nb = SDL_min(SDL_JoystickNumButtons(WS.js), 128), kind = ws_step[WS.step].kind; char how[16];
    Sint16 v[16]; bool moved = false; for (int a = 0; a < na; a++) { v[a] = SDL_JoystickGetAxis(WS.js, a); if (abs(v[a] - WS.last[a]) > 1500) { moved = true; WS.last[a] = v[a]; } }
    if (moved || !WS.still) WS.still = now;
    const bool settled = now - WS.still > 450;
    if (WS.ph == 0) { if (!settled) return; memcpy(WS.rest, v, sizeof v); for (int b = 0; b < nb; b++) WS.btn[b] = SDL_JoystickGetButton(WS.js, b); WS.ph = 1; WS.still = 0; return; }
    if (WS.ph == 2) {                                 /* back where it rests: rest and end tell which way it runs, and whether it is half an axis */
        if (abs(v[WS.ax] - WS.held) < 8000 || !settled) return;
        const int r = v[WS.ax]; const bool half = kind == WS_PEDAL && abs(r) < 7000;
        snprintf(how, sizeof how, "%sa%d%s", !half ? "" : WS.held > 0 ? "+" : "-", WS.ax, !half && (kind == WS_STEER ? WS.held > r : WS.held < r) ? "~" : "");
        if (kind == WS_STEER) WS.steer = WS.ax;
        ws_next(how); return;
    }
    if (kind != WS_BUTTON) {
        int a1 = -1, most = 11000; for (int a = 0; a < na; a++) if (!(kind == WS_PEDAL && a == WS.steer) && abs(v[a] - WS.rest[a]) > most) { most = abs(v[a] - WS.rest[a]); a1 = a; }
        if (a1 >= 0) { if (settled) { WS.ax = a1; WS.held = v[a1]; WS.ph = 2; WS.still = 0; } return; }
        if (kind == WS_STEER) return;
    }
    for (int b = 0; b < nb; b++) { const Uint8 d = SDL_JoystickGetButton(WS.js, b); if (d && !WS.btn[b]) { snprintf(how, sizeof how, "b%d", b); ws_next(how); return; } WS.btn[b] = d; }
    for (int h = 0; h < SDL_JoystickNumHats(WS.js); h++) { const Uint8 d = SDL_JoystickGetHat(WS.js, h); if (d == 1 || d == 2 || d == 4 || d == 8) { WS.hat = true; snprintf(how, sizeof how, "h%d.%d", h, d); ws_next(how); return; } }
}

/* ---- the check: a pretend wheel with the usual awkward pedals (both rest at +32767), steered through every step ---- */
static int ws_selftest(void)
{
#if SDL_VERSION_ATLEAST(2, 24, 0)
    int idx = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_WHEEL, 4, 12, 1); if (idx < 0) { printf("wheel test: no virtual joystick (%s)\n", SDL_GetError()); return 1; }
    SDL_Joystick *j = SDL_JoystickOpen(idx); int k = 0; while (ws_dev(k) >= 0 && ws_dev(k) != idx) k++;
    SDL_JoystickSetVirtualAxis(j, 2, 32767); SDL_JoystickSetVirtualAxis(j, 3, 32767); SDL_JoystickUpdate();
    char keep[WS_MAX][700]; const int keepn = ws_n; memcpy(keep, ws_line, sizeof keep); if (!ws_begin(k)) return 1;
    Uint64 t = 1000; int step = -1, ph = -1; Uint64 since = 0;
    for (int f = 0; f < 4000 && WS.js; f++, t += 16) {
        if (WS.step != step || WS.ph != ph) { step = WS.step; ph = WS.ph; since = t; }
        const int s = step, kind = ws_step[s].kind; const bool doit = ph == 1 && t - since > 100;
        SDL_JoystickSetVirtualAxis(j, 0, s == 0 && doit ? -32768 : 0); SDL_JoystickSetVirtualAxis(j, 2, s == 1 && doit ? -32768 : 32767); SDL_JoystickSetVirtualAxis(j, 3, s == 2 && doit ? -32768 : 32767);
        for (int b = 0; b < 12; b++) SDL_JoystickSetVirtualButton(j, b, kind == WS_BUTTON && doit && b == s);
        if (ph == 1 && kind != WS_BUTTON && t - since > 100) { SDL_JoystickSetVirtualAxis(j, s ? s + 1 : 0, -32768); }
        ws_poll(t);
    }
    const char *want = "leftx:a0,righttrigger:a2~,lefttrigger:a3~,start:b3,back:b4,rightshoulder:b5,leftshoulder:b6,a:b7,b:b8,x:b9,y:b10,dpup:h0.1";
    bool ok = !WS.js && ws_n && strstr(ws_line[ws_n - 1], want); SDL_GameController *gc = SDL_GameControllerOpen(idx);
    SDL_JoystickSetVirtualAxis(j, 0, -32768); SDL_JoystickSetVirtualAxis(j, 2, -32768); SDL_JoystickSetVirtualAxis(j, 3, 32767); SDL_JoystickUpdate();
    const int lx = gc ? (SDL_GameControllerGetAxis)(gc, SDL_CONTROLLER_AXIS_LEFTX) : 0, rt = gc ? (SDL_GameControllerGetAxis)(gc, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) : 0, lt = gc ? (SDL_GameControllerGetAxis)(gc, SDL_CONTROLLER_AXIS_TRIGGERLEFT) : -1;
    ok = ok && lx < -32000 && rt > 32000 && lt >= 0 && lt < 500;
    printf("wheel test: %s\n%s\nsteering %d accelerator %d brake %d; %s\n", ok ? "PASS" : "FAIL", ws_n ? ws_line[ws_n - 1] : "(no line)", lx, rt, lt, WS.done);
    memcpy(ws_line, keep, sizeof keep); ws_n = keepn; ws_save(); return !ok;
#else
    return 1;
#endif
}
#endif
