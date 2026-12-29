/* ---- THE NEW MENU (engine/eng_ui_new.h): Prop Cycle's settings as pages of rows, for the keys and a pad too -------------------------------
 * The classic menu bar stays: Display > Menu style, and for this once from Tools (its level jumps, maps and object lists). */
#include "../engine/eng_stick.h"
#include "../engine/eng_ui_new.h"
static bool classic_once, pc_quit; static int pc_tab, pc_row;
enum { PC_FILE, PC_DISPLAY, PC_SCREEN, PC_AUDIO, PC_CONTROLS, PC_TOOLS, PC_N };
enum { PD_WIDE, PD_MODE, PD_RES, PD_ASPECT, PD_HUD, PD_FPS, PD_TEXF, PD_ANISO, PD_FX, PD_MENU, PD_STYLE, PD_N };
static const char *const pc_name[PC_N] = { "File", "Display", "Screen", "Audio", "Controls", "Tools" };
static const int pc_boxes[4] = { 0, 25, 50, 100 }; static int pc_box = 3;
static bool pc_new(void) { return menu_new && !classic_once; }
static int pc_volume(void) { return (int)(audio_hle_volume() * 100.0f + 0.5f); }
static bool pc_tabs(int i, const char **n, bool *cur) { if (i < 0 || i >= PC_N) return false; *n = pc_name[i]; *cur = i == pc_tab; return true; }
static void pc_pick(int i) { if (i >= 0 && i < PC_N) { pc_tab = i; pc_row = 0; rebinding = -1; } }
static int pc_rows(void) { return pc_tab == PC_FILE ? 5 : pc_tab == PC_DISPLAY ? PD_N : pc_tab == PC_SCREEN ? crt_rows() : pc_tab == PC_AUDIO ? 2 : pc_tab == PC_CONTROLS ? ACT_COUNT + 6 : 2; }
static bool restart_req;                               /* (set further down: the file's own) */
static int pc_sel(void) { return pc_row; }
static void pc_choose(int r) { pc_row = r; }
static int pc_cyc(int v, int d, int n) { return ((v + (d ? d : 1)) % n + n) % n; }
static bool pc_get(int r, char *l, size_t ln, char *v, size_t vn, bool *val, bool *on)
{
    extern int input_test_on(void), g_eng_tex_filter_setting, g_eng_tex_aniso_setting, g_sprite_smooth, flight_rec_active(void);
    if (r < 0 || r >= pc_rows()) return false; *l = *v = 0; *val = pc_tab == PC_DISPLAY || pc_tab == PC_AUDIO || pc_tab == PC_SCREEN; *on = true;
    if (pc_tab == PC_FILE) { static const char *const n[5] = { "Resume", "Save state  (F5)", "Load state  (F4)", "Restart", "Exit" }; snprintf(l, ln, "%s", n[r]); }
    else if (pc_tab == PC_SCREEN) { crt_text(r, l, ln, v, vn); *on = crt_on(r); }
    else if (pc_tab == PC_DISPLAY) switch (r) {
        case PD_WIDE: snprintf(l, ln, "Widescreen"); snprintf(v, vn, "%s", widescreen ? "ON (fill the window)" : "OFF (4:3)"); break;
        case PD_MODE: snprintf(l, ln, "Window mode"); snprintf(v, vn, "%s", win_mode == 2 ? "Fullscreen (exclusive)" : win_mode ? "Fullscreen (desktop)" : "Windowed"); break;
        case PD_RES: snprintf(l, ln, "Resolution"); if (want_w > 0) snprintf(v, vn, "%d x %d", want_w, want_h); else snprintf(v, vn, "Native (window size)"); break;
        case PD_ASPECT: snprintf(l, ln, "Aspect ratio"); snprintf(v, vn, "%s", aspects[cur_aspect].label); *on = !widescreen; break;
        case PD_HUD: snprintf(l, ln, "Widescreen HUD"); snprintf(v, vn, "%s", wide_hud_edges ? "at the corners" : "in the middle"); *on = widescreen; break;
        case PD_FPS: snprintf(l, ln, "Frame rate"); snprintf(v, vn, "%s", eng_vsync_rate_name(g_ui_fps)); break;
        case PD_TEXF: { static const char *const t[5] = { "Off (arcade)", "Bilinear", "Sharp", "Trilinear", "Sharp trilinear" }; snprintf(l, ln, "3D texture filter"); snprintf(v, vn, "%s", t[g_eng_tex_filter_setting < 0 || g_eng_tex_filter_setting > 4 ? 0 : g_eng_tex_filter_setting]); break; }
        case PD_ANISO: snprintf(l, ln, "Anisotropic filter"); if (g_eng_tex_aniso_setting) snprintf(v, vn, "%dx", g_eng_tex_aniso_setting); else snprintf(v, vn, "Off"); *on = g_eng_tex_filter_setting >= 3; break;
        case PD_FX: snprintf(l, ln, "Effects (dust, mud, spray)"); snprintf(v, vn, "%s", g_sprite_smooth ? "Smooth" : "Off (arcade)"); break;
        case PD_MENU: snprintf(l, ln, "Menu size"); snprintf(v, vn, "Fits the screen by itself"); *on = false; break;
        default: snprintf(l, ln, "Menu style"); snprintf(v, vn, "New"); break; }
    else if (pc_tab == PC_AUDIO) { snprintf(l, ln, "%s", r ? "Quick volume" : "Volume"); if (r && pc_box == 0) snprintf(v, vn, "Mute"); else snprintf(v, vn, "%d%%", r ? pc_boxes[pc_box] : pc_volume()); }
    else if (pc_tab == PC_CONTROLS) {
        if (r == 0) { snprintf(l, ln, "Test mode"); snprintf(v, vn, "%s", input_test_on() ? "ON" : "OFF"); return true; }      /* (first, as in every other game) */
        if (r == 1) { snprintf(l, ln, "Service button"); snprintf(v, vn, "press"); return true; }
        r -= 2;
        if (r == 0) { snprintf(l, ln, "Free play"); snprintf(v, vn, "%s", W16(0x3FF4) ? "ON" : "OFF"); *val = true; }
        else if (r <= ACT_COUNT) { const char *k = SDL_GetScancodeName(ui_binding[r - 1]); snprintf(l, ln, "%s", act_names[r - 1]); snprintf(v, vn, "%s", rebinding == r - 1 ? "press it now..." : k && *k ? k : "not set"); }
        else if (r == ACT_COUNT + 1) snprintf(l, ln, "Reset to defaults");
        else { eng_pad_text(r - ACT_COUNT - 2, l, ln, v, vn); *val = true; }
    }
    else if (r == 0) { snprintf(l, ln, "Record the flight"); snprintf(v, vn, "%s", flight_rec_active() ? "ON" : "OFF"); }
    else snprintf(l, ln, "Level jumps, maps and object lists");
    return true;
}
static void pc_press(int r, int d)
{
    extern int input_test_on(void), g_eng_tex_filter_setting, g_eng_tex_aniso_setting, g_sprite_smooth, g_wide_hud_center, flight_rec_active(void);
    extern void input_set_test(int), input_service_pulse(void), flight_rec_start(void), flight_rec_stop(void); void eng_ss_ui_save(void), eng_ss_ui_load(void);
    char l[80], v[80]; bool val, on; if (!pc_get(r, l, sizeof l, v, sizeof v, &val, &on) || !on) return;
    if (pc_tab == PC_FILE) {
        if (r == 3) { restart_req = true; pc_quit = true; return; }
        if (r == 4) { pc_quit = true; return; }
        if (r == 1) eng_ss_ui_save(); else if (r == 2) eng_ss_ui_load();
        menu_open = false; return;
    }
    if (pc_tab == PC_TOOLS) { if (r) { classic_once = true; return; } if (flight_rec_active()) flight_rec_stop(); else flight_rec_start(); return; }
    if (pc_tab == PC_SCREEN) crt_change(r, d);
    else if (pc_tab == PC_AUDIO) {
        if (r == 0) { int n = pc_volume() + (d ? d * 5 : 10); if (n > 100) n = d ? 100 : 0; if (n < 0) n = 0; audio_hle_set_volume((float)n / 100); }
        else if (d) { pc_box += d; if (pc_box < 0) pc_box = 0; if (pc_box > 3) pc_box = 3; return; }
        else audio_hle_set_volume((float)pc_boxes[pc_box] / 100);
    } else if (pc_tab == PC_CONTROLS) {
        if (r < 2) { if (r == 0) input_set_test(!input_test_on()); else input_service_pulse(); menu_open = false; return; }
        r -= 2;
        if (r == 0) { const int n = !W16(0x3FF4); W16_SET(0x3FF4, n); g_freeplay_cfg = n; }
        else if (r <= ACT_COUNT) { rebinding = r - 1; return; }
        else if (r == ACT_COUNT + 1) ui_controls_defaults();
        else { eng_pad_change(r - ACT_COUNT - 2, d); return; }
    } else switch (r) {
        case PD_WIDE: widescreen = !widescreen; break;
        case PD_MODE: win_mode = pc_cyc(win_mode, d, 3); apply_display(); break;
        case PD_RES: {
            if (nmodes == 0) build_modes();
            int at = -1; for (int i = 0; i < nmodes; i++) if (modes[i].w == want_w && modes[i].h == want_h) at = i;
            at = pc_cyc(at + 1, d, nmodes + 1) - 1; want_w = at < 0 ? 0 : modes[at].w; want_h = at < 0 ? 0 : modes[at].h;
            if (want_w > 0 && (double)want_w / want_h > 1.4 && !widescreen && cur_aspect != 0) widescreen = 1;      /* a wide resolution is what widescreen is for */
            if (win_mode == 2) apply_display();
            break; }
        case PD_ASPECT: cur_aspect = pc_cyc(cur_aspect, d, NASPECT); break;
        case PD_HUD: wide_hud_edges = !wide_hud_edges; g_wide_hud_center = !wide_hud_edges; break;
        case PD_FPS: g_ui_fps = eng_vsync_rate_step(g_ui_fps, d ? d : 1); break;
        case PD_TEXF: g_eng_tex_filter_setting = pc_cyc(g_eng_tex_filter_setting, d, 5); break;
        case PD_ANISO: { static const int lv[5] = { 0, 2, 4, 8, 16 }; int i = 0; while (i < 4 && lv[i] != g_eng_tex_aniso_setting) i++; g_eng_tex_aniso_setting = lv[pc_cyc(i, d, 5)]; break; }
        case PD_FX: g_sprite_smooth = !g_sprite_smooth; break;
        case PD_STYLE: menu_new = false; break;
        default: return; }
    ui_controls_save();
}
static float pc_bar(int r, float at) { if (pc_tab != PC_AUDIO || r) return -1; if (at >= 0) { audio_hle_set_volume((float)((int)(at * 20 + 0.5f) * 5) / 100); ui_controls_save(); } return audio_hle_volume(); }
static void pc_help(char *w, size_t wn, char *m, size_t mn)
{
    (void)w; (void)wn; if (pc_tab != PC_TOOLS || pc_row < 0) return;
    snprintf(m, mn, "%s", pc_row ? "Opens the classic menu this once: Levels, Maps, Objects, Billboards and Banners." : "Writes the flight to a file, frame by frame, for looking into a fault. F9 does the same.");
}
static bool pc_event(SDL_Event *e)                     /* the keys and a pad, as in the other games' menus; true = taken */
{
    enum { NO, UP, DOWN, LEFT, RIGHT, OK, PREV, NEXT, BACK }; int k = NO; const int n = pc_rows();
    if (e->type == SDL_KEYDOWN) switch (e->key.keysym.scancode) {
        case SDL_SCANCODE_UP: k = UP; break; case SDL_SCANCODE_DOWN: k = DOWN; break; case SDL_SCANCODE_LEFT: k = LEFT; break; case SDL_SCANCODE_RIGHT: k = RIGHT; break;
        case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: case SDL_SCANCODE_SPACE: if (!e->key.repeat) k = OK; break;
        case SDL_SCANCODE_TAB: if (!e->key.repeat) k = e->key.keysym.mod & KMOD_SHIFT ? PREV : NEXT; break; case SDL_SCANCODE_PAGEUP: k = PREV; break; case SDL_SCANCODE_PAGEDOWN: k = NEXT; break; default: break; }
    else if (e->type == SDL_CONTROLLERBUTTONDOWN) switch (e->cbutton.button) {
        case SDL_CONTROLLER_BUTTON_DPAD_UP: k = UP; break; case SDL_CONTROLLER_BUTTON_DPAD_DOWN: k = DOWN; break; case SDL_CONTROLLER_BUTTON_DPAD_LEFT: k = LEFT; break; case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: k = RIGHT; break;
        case SDL_CONTROLLER_BUTTON_A: k = OK; break; case SDL_CONTROLLER_BUTTON_B: case SDL_CONTROLLER_BUTTON_START: k = BACK; break; case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: k = PREV; break; case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: k = NEXT; break; default: break; }
    else if (e->type == SDL_CONTROLLERAXISMOTION) {
        static const int way[5] = { NO, UP, DOWN, LEFT, RIGHT }; static eng_pad_nav_t stick; k = way[eng_pad_nav(&stick, e)];      /* one step a push (eng_stick.h) */
    }
    if (rebinding >= 0) { if (k == BACK) rebinding = -1; return k != NO; }
    if (pc_row >= n) pc_row = n - 1;
    switch (k) {
    case UP: pc_row = pc_row <= -1 ? n - 1 : pc_row - 1; break; case DOWN: pc_row = pc_row >= n - 1 ? -1 : pc_row + 1; break;
    case PREV: pc_pick((pc_tab + PC_N - 1) % PC_N); break; case NEXT: pc_pick((pc_tab + 1) % PC_N); break; case BACK: ui_toggle(); break;
    case LEFT: case RIGHT: { const int d = k == LEFT ? -1 : 1; if (pc_row < 0) { pc_pick((pc_tab + PC_N + d) % PC_N); pc_row = -1; } else { char l[80], v[80]; bool val, on; if (pc_get(pc_row, l, sizeof l, v, sizeof v, &val, &on) && val) pc_press(pc_row, d); } break; }
    case OK: if (pc_row < 0) pc_row = 0; else pc_press(pc_row, 0); break;
    default: return e->type == SDL_KEYDOWN || e->type == SDL_KEYUP; }
    return true;
}
static void pc_draw(float W, float H)
{
    static nu_menu m = { "Prop Cycle", false, NULL, pc_tabs, pc_pick, pc_rows, pc_sel, pc_choose, pc_get, pc_press, pc_bar, NULL, pc_help };
    m.taking = rebinding >= 0 ? "Press the new key" : NULL;
    if (pc_tab != PC_AUDIO || pc_row != 1) for (int k = 0; k < 4; k++) if (pc_boxes[k] == pc_volume()) pc_box = k;
    nu_draw(ctx, g_win, &m, W, H); nk_sdl_render(NK_ANTI_ALIASING_ON);
}
