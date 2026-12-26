/*
 * eng_ui.c -- see eng_ui.h. The panel is Rave Racer's (raverace/src/rr_ui.c), made game-independent: the pages are
 * tables of callbacks, and the File / Display / Audio pages every game shares live here.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <SDL.h>
#include "eng_gl.h"

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_IMPLEMENTATION
#define NK_SDL_GL2_IMPLEMENTATION
#include "../third_party/nuklear.h"
#include "../third_party/nuklear_sdl_gl2.h"
#include "eng_nk_style.h"
#include "eng_nk_click.h"
#include "eng_ui_size.h"
#include "eng_stick.h"
#include "eng_more_ways.h"
#include "eng_cfg.h"

#include "eng_ui.h"
#include "link_host.h"
#include "eng_crosshair.h"
#include "eng_vsync.h"
#include "eng_display.h"
#include "link_lights_nk.h"
#include "tex_bake.h"

#define MAXPAGES 10
static struct nk_context *ctx;
static SDL_Window *uwin;
static bool open_, quit_req, restart_req;
static float ui_scale = 1.0f;                 /* drawable pixels per window unit (HiDPI) */
static const eng_ui_page *pages[MAXPAGES];
static int npages;
static int tab, row;                          /* row -1 = the title strip */
static bool kb_moved;                         /* keep the selected row in view after a key */
static void (*cap_cb)(SDL_Scancode, void *);
static bool (*input_cap_cb)(const SDL_Event *, void *);
static void *cap_u;

static int cyc(int v, int d, int n) { return ((v + d) % n + n) % n; }
static int menu_size = -1;                              /* Display > Menu size (engine/eng_ui_size.h); read from the settings at the first drawing */
static void menu_fit(void) { if (menu_size < 0) menu_size = uis_parse(eng_cfg_get("menu_size")); uis_fit(ctx, uwin, menu_size); }

/* ---- File ------------------------------------------------------------------ */
/* SAVE STATES: a game that has them sets both hooks (F5 / F4 call them too); the File page then shows the two rows */
void (*eng_ui_state_save)(void), (*eng_ui_state_load)(void);
static int file_n(void) { return (eng_ui_state_save ? 5 : 3) + eng_more_ways(); }
static int file_row(int r)      /* 0 Resume, 1 Save state, 2 Load state, 3 Restart, 4 Exit (always the last row), 5 More ways to play */
{
    if (eng_more_ways() && r >= file_n() - 2) return r == file_n() - 1 ? 4 : 5;
    return eng_ui_state_save || r == 0 ? r : r + 2;
}
static bool file_val(int r) { (void)r; return false; }
static void file_text(int r, char *l, size_t ln, char *v, size_t vn)
{
    static const char *const name[6] = { "Resume", "Save state  (F5)", "Load state  (F4)", "Restart", "Exit", "More ways to play" };   /* (a File row is a button: its NAME shows) */
    r = file_row(r);
    snprintf(l, ln, "%s", name[r]);
    *v = 0;
}
static void file_change(int r, int dir)
{
    if (dir != 0) return;
    r = file_row(r);
    if (r == 0) open_ = false;
    else if (r == 1) { open_ = false; eng_ui_state_save(); }
    else if (r == 2) { open_ = false; eng_ui_state_load(); }
    else if (r == 3) { restart_req = true; quit_req = true; }     /* power-cycle: the host re-launches the program */
    else { if (r == 5) eng_more_ways_ask(); quit_req = true; }
}
static const eng_ui_page page_file = { "File", 220, 0, 0, file_n, file_val, NULL, file_text, file_change, NULL };

/* ---- Display: the choices of engine/eng_display.h ------------------------------ */
enum { D_WIDE, D_MODE, D_SIZE, D_RES, D_ASPECT, D_SCALING, D_HUD, D_FPS, D_TIMING, D_TEXF, D_ANISO, D_FX, D_BRIGHT, D_CONTRAST, D_MENU, D_STYLE, D_CROSS, D_XIMG, D_N };   /* D_CROSS.. last: only light-gun games show them; D_TEXF only a game with textured polygons; D_FX only a game that names its effect sprites */
static bool new_on(void); static void new_set(int on);      /* the new menu (eng_ui_new.h) */
static bool disp_has(int r) { return !(((r == D_WIDE || r == D_HUD) && g_eng_disp_no_wide) || ((r == D_TEXF || r == D_ANISO) && !g_eng_tex_filter_known) || (r == D_FX && !g_eng_fx_known) || (r >= D_CROSS && !g_eng_disp_light_gun)); }
static int disp_n(void) { int n = 0; for (int r = 0; r < D_N; r++) n += disp_has(r); return n; }
static int disp_row(int i) { for (int r = 0; r < D_N; r++) if (disp_has(r) && i-- == 0) return r; return D_N - 1; }   /* menu line -> D_ row: the lines a game does not have are left out */
static bool disp_enabled(int r)
{
    r = disp_row(r);
    if (r == D_MODE || r == D_SIZE) { if (g_eng_disp_fixed_window) return false; }
    if (r == D_SIZE) return g_eng_disp.winmode == 0;
    if (r == D_HUD) return g_eng_disp.wide;
    if (r == D_XIMG) return g_eng_disp.crosshair;
    if (r == D_MENU) return !new_on();
    if (r == D_BRIGHT || r == D_CONTRAST) return g_eng_disp_adjust;
    if (r == D_ANISO) return g_eng_disp.tex_filter >= 3;     /* anisotropy rides on the trilinear modes' mips */
    return true;
}
static void disp_text(int r, char *l, size_t ln, char *v, size_t vn)
{
    r = disp_row(r);
    *v = 0;
    switch (r) {
    case D_WIDE:    snprintf(l, ln, "Widescreen"); snprintf(v, vn, "%s", !g_eng_disp.wide ? "OFF (4:3)" : g_eng_disp.wide_169 ? "ON (16:9)" : "ON (fill the window)"); break;
    case D_MODE:    snprintf(l, ln, "Window mode"); snprintf(v, vn, "%s", g_eng_disp_fixed_window ? "Set by the screens' layout" : eng_disp_winmode_name(g_eng_disp.winmode)); break;
    case D_SIZE:    snprintf(l, ln, "Window size");
                    snprintf(v, vn, "%dx  (%d x %d)", g_eng_disp.scale, eng_disp_win_w(g_eng_disp.scale), eng_disp_win_h(g_eng_disp.scale)); break;
    case D_RES:     snprintf(l, ln, "Resolution"); eng_disp_res_label(g_eng_disp.res_w, g_eng_disp.res_h, v, vn); break;
    case D_ASPECT:  snprintf(l, ln, "Aspect ratio");   /* widescreen on: the wide picture's shape; off: how the 4:3 picture is shown */
                    snprintf(v, vn, "%s", g_eng_disp.wide ? (g_eng_disp.wide_169 ? "16:9" : "Fill the window") : eng_disp_aspect_name(g_eng_disp.aspect)); break;
    case D_SCALING: snprintf(l, ln, "Scaling"); snprintf(v, vn, "%s", eng_disp_scaling_name(g_eng_disp.scaling)); break;
    case D_HUD:     snprintf(l, ln, "Widescreen HUD"); snprintf(v, vn, "%s", g_eng_disp.hud_edges ? "at the screen edges" : "original (4:3 centre)"); break;
    case D_TEXF:    { static const char *const nm[5] = { "Off (arcade)", "Bilinear (3D only)", "Sharp bilinear (3D only)", "Trilinear (3D only)", "Sharp trilinear (3D only)" };
                      snprintf(l, ln, "3D texture filter"); snprintf(v, vn, "%s", nm[g_eng_disp.tex_filter < 0 || g_eng_disp.tex_filter > 4 ? 0 : g_eng_disp.tex_filter]); break; }
    case D_ANISO:   snprintf(l, ln, "Anisotropic filter"); if (g_eng_disp.tex_aniso) snprintf(v, vn, "%dx", g_eng_disp.tex_aniso); else snprintf(v, vn, "Off"); break;
    case D_FX:      snprintf(l, ln, "Effects (dust, mud, spray)"); snprintf(v, vn, "%s", g_eng_disp.fx_filter ? "Smooth (2D effects only)" : "Off (arcade)"); break;
    case D_FPS:     snprintf(l, ln, "Frame rate"); snprintf(v, vn, "%s", eng_vsync_rate_name(g_eng_disp.fps)); break;
    case D_TIMING:  snprintf(l, ln, "Frame timing"); link_timing_text(v, vn); break;   /* (link.cfg timing=: engine/link_host.c) */
    case D_BRIGHT:  snprintf(l, ln, "Brightness %+d", g_eng_disp.brightness); break;
    case D_CONTRAST: snprintf(l, ln, "Contrast %+d", g_eng_disp.contrast); break;
    case D_CROSS:   snprintf(l, ln, "Crosshair"); snprintf(v, vn, "%s", g_eng_disp.crosshair ? "ON" : "OFF"); break;
    case D_MENU:    snprintf(l, ln, "Menu size"); if (new_on()) snprintf(v, vn, "Fits the screen by itself"); else uis_text(menu_size, v, vn); break;
    case D_STYLE:   snprintf(l, ln, "Menu style"); snprintf(v, vn, "%s", new_on() ? "New" : "Classic"); break;
    case D_XIMG:    snprintf(l, ln, "Crosshair image"); snprintf(v, vn, eng_xhair_count() ? "%s" : "%s (no PNG in crosshairs/)", eng_xhair_name()); break;
    }
}
static void disp_change(int r, int dir)
{
    if (!disp_enabled(r)) return;
    r = disp_row(r);
    const int d = dir ? dir : 1;
    switch (r) {
    case D_WIDE:    eng_disp_set_wide(!g_eng_disp.wide); break;
    case D_MODE:    eng_disp_set_winmode(cyc(g_eng_disp.winmode, d, 3)); break;
    case D_SIZE:    eng_disp_set_scale(cyc(g_eng_disp.scale - 1, d, 4) + 1); break;
    case D_RES: {
        int i = 0, n = eng_disp_res_count(), w, h;
        for (int k = 0; k < n; k++) { eng_disp_res_get(k, &w, &h); if (w == g_eng_disp.res_w && h == g_eng_disp.res_h) i = k; }
        eng_disp_res_get(cyc(i, d, n), &w, &h);
        eng_disp_set_res(w, h);
        break; }
    case D_ASPECT:  if (g_eng_disp.wide) eng_disp_set_wide_169(!g_eng_disp.wide_169); else eng_disp_set_aspect(cyc(g_eng_disp.aspect, d, 4)); break;
    case D_SCALING: eng_disp_set_scaling(cyc(g_eng_disp.scaling, d, 3)); break;
    case D_HUD:     eng_disp_set_hud_edges(!g_eng_disp.hud_edges); break;
    case D_FX:      eng_disp_set_fx(!g_eng_disp.fx_filter); break;
    case D_FPS:     eng_disp_set_fps(eng_vsync_rate_step(g_eng_disp.fps, d)); break;
    case D_TIMING:  link_timing_change(); break;
    case D_TEXF:    eng_disp_set_texfilter(cyc(g_eng_disp.tex_filter, d, 5)); break;
    case D_ANISO:   { static const int lv[5] = { 0, 2, 4, 8, 16 }; int i = 0; for (int k = 0; k < 5; k++) if (lv[k] == g_eng_disp.tex_aniso) i = k;
                      eng_disp_set_texaniso(lv[cyc(i, d, 5)]); break; }
    case D_BRIGHT:  eng_disp_set_brightness(dir ? g_eng_disp.brightness + 5 * dir : 0); break;      /* Enter: back to the board's picture */
    case D_CONTRAST: eng_disp_set_contrast(dir ? g_eng_disp.contrast + 5 * dir : 0); break;
    case D_CROSS:   eng_disp_set_crosshair(!g_eng_disp.crosshair); break;
    case D_STYLE:   new_set(!new_on()); break;
    case D_MENU:    menu_size = cyc(menu_size, d, UIS_N + 1); eng_cfg_set("menu_size", uis_value(menu_size)); break;
    case D_XIMG:    eng_xhair_step(d); break;
    }
}
static void labelf(nk_flags align, const char *fmt, ...)
{
    char b[160];
    va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    nk_label(ctx, b, align);
}
static void disp_notes(void (*line)(const char *fmt, ...))
{
    (void)line;
    int rw, rh, ow, oh;
    eng_disp_render_size(&rw, &rh);
    SDL_GL_GetDrawableSize(uwin, &ow, &oh);
    nk_spacing(ctx, 1);
    labelf(NK_TEXT_LEFT, "Rendering %d x %d  ->  window %d x %d", rw, rh, ow, oh);
    labelf(NK_TEXT_LEFT, "Resolution = render size; the window keeps its size.");
    labelf(NK_TEXT_LEFT, g_eng_disp.wide ? "Widescreen: more of the scene at the sides." : " ");
    /* the resolutions as a scrollable list, as in Prop Cycle's Display menu (a combo would be a popup inside a popup) */
    nk_layout_row_dynamic(ctx, 18, 1);
    nk_label(ctx, "Resolution (render size, scaled to the window)", NK_TEXT_LEFT);
    nk_layout_row_dynamic(ctx, 132, 1);
    if (nk_group_begin(ctx, "resolutions", NK_WINDOW_BORDER)) {
        nk_layout_row_dynamic(ctx, 18, 1);
        for (int i = 0; i < eng_disp_res_count(); i++) {
            int w, h; char b[64];
            eng_disp_res_get(i, &w, &h);
            eng_disp_res_label(w, h, b, sizeof b);
            const bool on = w == g_eng_disp.res_w && h == g_eng_disp.res_h;
            if (nk_option_label(ctx, b, on) && !on) eng_disp_set_res(w, h);
        }
        nk_group_end(ctx);
    }
}
static const eng_ui_page page_display = { "Display", 580, 220, 26, disp_n, NULL, disp_enabled, disp_text, disp_change, disp_notes };

/* ---- Audio ------------------------------------------------------------------- */
static const eng_ui_mixer *mixer;                              /* the game's speakers under the Volume row (eng_ui_set_mixer) */
void eng_ui_set_mixer(const eng_ui_mixer *m) { mixer = m; }
static int aud_n(void) { return 2 + (mixer ? mixer->rows() : 0); }   /* Volume, the speakers, then the volume boxes (our fork: a row for the keys) */
static bool aud_boxes(int r) { return r == aud_n() - 1; }
static void aud_text(int r, char *l, size_t ln, char *v, size_t vn)
{
    if (aud_boxes(r)) { snprintf(l, ln, "Volume boxes"); *v = 0; return; }
    if (r > 0) { snprintf(l, ln, "%s", mixer->name(r - 1)); snprintf(v, vn, "%d%%", mixer->get(r - 1)); return; }
    snprintf(l, ln, "Volume"); snprintf(v, vn, "%d%%", g_eng_disp.volume);
}
static void aud_change(int r, int dir)
{
    if (aud_boxes(r)) { const int v = eng_vol_box_key(dir, g_eng_disp.volume); if (v >= 0) eng_disp_set_volume(v); return; }   /* Left / Right pick a box, Enter sets it */
    if (r > 0) {                                             /* a mixer row: 5% steps, Enter back to 100% */
        const int m = mixer->get(r - 1) + dir * 5;
        mixer->set(r - 1, dir == 0 ? 100 : m < 0 ? 0 : m > mixer->max ? mixer->max : m);
        return;
    }
    int v = g_eng_disp.volume + (dir ? dir * 5 : 10);
    if (v > 100) v = dir ? 100 : 0;                          /* Enter wraps 100 -> mute */
    if (v < 0) v = 0;
    eng_disp_set_volume(v);
}
static void aud_notes(void (*line)(const char *fmt, ...))
{
    (void)line;
    eng_vol_boxes(ctx, aud_boxes(row), g_eng_disp.volume, eng_disp_set_volume);
}
static const eng_ui_page page_audio = { "Audio", 300, 120, 26, aud_n, NULL, NULL, aud_text, aud_change, aud_notes };

/* ---- the panel ------------------------------------------------------------------- */
static int nrows(int t) { return pages[t]->nrows(); }
static bool has_value(int t, int r) { return pages[t]->has_value ? pages[t]->has_value(r) : true; }
static bool row_enabled(int t, int r) { return pages[t]->enabled ? pages[t]->enabled(r) : true; }
static bool is_audio(int t) { return pages[t] == &page_audio; }

static const char *game_name = "Game";            /* eng_ui_init's title: the name of a page that has none (the game's own page) */
/* the Screen page: the kind of screen the picture is shown on (engine/eng_crt.h) */
#define CRT_GET(k) eng_cfg_get(k)
#define CRT_SET(k, v) eng_cfg_set(k, v)
#define CRT_GUN g_eng_disp_light_gun
#include "eng_crt.h"
static const eng_ui_page page_screen = { "Screen", 480, 150, 0, crt_rows, NULL, crt_on, crt_text, crt_change, NULL };
void eng_ui_screen(int x, int y, int w, int h, int ww, int wh) { crt_draw(x, y, w, h, ww, wh); }

bool eng_ui_screen_on(void) { crt_read(); return crt_val[CRT_TYPE] > 0; }

#define PNAME(t) (pages[t]->name ? pages[t]->name : game_name)
static bool net_page(const eng_ui_page *p) { return p->name && (!strcmp(p->name, "Network") || !strcmp(p->name, "Online")); }
/* the Controls page of every game ends with the two stick rows of eng_stick.h */
static const eng_ui_page *ctl_src; static eng_ui_page ctl_page;
static int  ctl_n(void) { return ctl_src->nrows() + eng_pad_rows(); }
static bool ctl_val(int r) { return r >= ctl_src->nrows() || !ctl_src->has_value || ctl_src->has_value(r); }
static bool ctl_on(int r) { return r >= ctl_src->nrows() || !ctl_src->enabled || ctl_src->enabled(r); }
static void ctl_text(int r, char *l, size_t ln, char *v, size_t vn) { const int n = ctl_src->nrows(); if (r < n) ctl_src->text(r, l, ln, v, vn); else eng_pad_text(r - n, l, ln, v, vn); }
static void ctl_change(int r, int dir) { const int n = ctl_src->nrows(); if (r < n) ctl_src->change(r, dir); else eng_pad_change(r - n, dir); }
static eng_pad_nav_t stick_nav;                          /* the left stick as the menu's D-pad */

/* every game's pages in one order: File, Display, Audio, Controls, the game's own page, then Network and Online last */
void eng_ui_add_page(const eng_ui_page *p)
{
    if (npages >= MAXPAGES) return;
    if (p->name && !strcmp(p->name, "Controls") && !ctl_src) {
        ctl_src = p; ctl_page = *p; ctl_page.nrows = ctl_n; ctl_page.has_value = ctl_val; ctl_page.enabled = ctl_on; ctl_page.text = ctl_text; ctl_page.change = ctl_change; p = &ctl_page;
    }
    int at = npages;
    if (!net_page(p)) while (at > 0 && net_page(pages[at - 1])) at--;
    memmove(pages + at + 1, pages + at, (size_t)(npages - at) * sizeof *pages);
    pages[at] = p; npages++;
}

#include "eng_ui_new.h"
/* a row with a slider: where it is, 0..1 (-1: it has none); at >= 0 puts it there */
static float new_bar(int r, float at)
{
    const eng_ui_page *p = pages[tab];
    if (p == &page_audio && r == 0) { if (at >= 0) eng_disp_set_volume((int)(at * 20 + 0.5f) * 5); return (float)g_eng_disp.volume / 100; }
    if (p == &page_audio && mixer && r <= mixer->rows() && !aud_boxes(r)) { if (at >= 0) mixer->set(r - 1, (int)(at * (float)mixer->max + 0.5f)); return (float)mixer->get(r - 1) / (float)mixer->max; }
    if (p == &page_display && (disp_row(r) == D_BRIGHT || disp_row(r) == D_CONTRAST)) {
        const bool b = disp_row(r) == D_BRIGHT; if (at >= 0) { const int v = (int)lroundf((at * 100 - 50) / 5) * 5; if (b) eng_disp_set_brightness(v); else eng_disp_set_contrast(v); }
        return (float)((b ? g_eng_disp.brightness : g_eng_disp.contrast) + 50) / 100; }
    return -1;
}
#define NU_BAR new_bar
#define NU_BOXES aud_boxes
#include "eng_ui_new_eng.h"
/* ENG_UI_DUMP=1 (tests: menu audits): every page's rows as text to the log, once, the first time the menu is drawn */
static void ui_dump(void)
{
    static int done; if (done || !getenv("ENG_UI_DUMP")) return; done = 1;
    for (int t = 0; t < npages; t++) {
        const int n = pages[t]->nrows ? pages[t]->nrows() : 0;
        fprintf(stderr, "[UIDUMP] == %s (%d rows)\n", PNAME(t), n);
        for (int r = 0; r < n; r++) { char l[160] = "", v[200] = ""; if (pages[t]->text) pages[t]->text(r, l, sizeof l, v, sizeof v); fprintf(stderr, "[UIDUMP] %s | %s | %s\n", PNAME(t), l, v); }
    }
}

bool eng_ui_init(SDL_Window *win, const char *title)
{
    if (title && *title) game_name = title;
    uwin = win;
    ctx = nk_sdl_init(win);
    if (!ctx) return false;
    /* HiDPI: draw at the drawable's density, lay out in window units (the backend's mouse coordinates are window units) */
    int ww, wh, ow, oh;
    SDL_GetWindowSize(win, &ww, &wh);
    SDL_GL_GetDrawableSize(win, &ow, &oh);
    ui_scale = ww > 0 ? (float)ow / ww : 1.0f;
    if (ui_scale < 1.0f) ui_scale = 1.0f;
    struct nk_font_atlas *atlas;
    nk_sdl_font_stash_begin(&atlas);
    uis_bake(atlas, 15, ui_scale);
    nu_fonts(atlas);
    nk_sdl_font_stash_end();
    uis_baked(15);
    uis_fit(ctx, win, 1);
    eng_nk_style_highlight(ctx);
    /* the three every game shares come first; the game's pages are added after */
    if (npages == 0) { pages[npages++] = &page_file; pages[npages++] = &page_display; pages[npages++] = &page_screen; pages[npages++] = &page_audio; }
    else {                                     /* pages were added before init: put the standard ones in front */
        const eng_ui_page *g[MAXPAGES]; int n = npages;
        memcpy(g, pages, sizeof g);
        npages = 0;
        pages[npages++] = &page_file; pages[npages++] = &page_display; pages[npages++] = &page_screen; pages[npages++] = &page_audio;
        for (int i = 0; i < n && npages < MAXPAGES; i++) pages[npages++] = g[i];
    }
    tab = 0; row = 0;                          /* File first */
    if (getenv("ENG_UI_OPEN")) {               /* tests: open on a page at startup, "<page>[:<row>]" */
        int p = 1, r = 0; sscanf(getenv("ENG_UI_OPEN"), "%d:%d", &p, &r);
        eng_ui_goto(p, r); open_ = true;
    }
    return true;
}
void eng_ui_shutdown(void) { if (ctx) nk_sdl_shutdown(); ctx = NULL; }
bool eng_ui_is_open(void) { return open_; }
bool eng_ui_quit_requested(void) { return quit_req; }
bool eng_ui_restart_requested(void) { return restart_req; }
void eng_ui_cancel_quit(void) { quit_req = restart_req = false; open_ = false; }
void eng_ui_set_open(bool on) {
    open_ = on; cap_cb = NULL;
    if (input_cap_cb) { input_cap_cb(NULL, cap_u); input_cap_cb = NULL; }
    if (on && row >= nrows(tab)) row = 0;
}
void eng_ui_input_begin(void) { if (ctx) { nk_input_begin(ctx); nkc_begin(); } }
void eng_ui_input_end(void)   { if (ctx) nk_input_end(ctx); }
void eng_ui_capture_key(void (*cb)(SDL_Scancode, void *), void *u) { input_cap_cb = NULL; cap_cb = cb; cap_u = u; }
void eng_ui_capture_input(bool (*cb)(const SDL_Event *, void *), void *u) { cap_cb = NULL; input_cap_cb = cb; cap_u = u; }
bool eng_ui_capturing(void) { return cap_cb != NULL || input_cap_cb != NULL; }
#define MAXLAYERS 4
static const eng_ui_layer *layers[MAXLAYERS]; static int nlayers;
void eng_ui_add_layer(const eng_ui_layer *l) { if (nlayers < MAXLAYERS) layers[nlayers++] = l; }
static bool layer_modal(void) { for (int i = 0; i < nlayers; i++) if (layers[i]->modal && layers[i]->modal()) return true; return false; }
void eng_ui_goto(int p, int r) { if (p >= 0 && p < npages) { tab = p; row = r; } }

/* one navigation step from the keyboard, a pad or a hat */
enum { K_UP, K_DOWN, K_LEFT, K_RIGHT, K_OK, K_BACK, K_TABPREV, K_TABNEXT, K_EXIT };
static void nav(int k)
{
    const int n = nrows(tab);
    switch (k) {
    case K_UP:    row = row <= -1 ? n - 1 : row - 1; break;
    case K_DOWN:  row = row >= n - 1 ? -1 : row + 1; break;
    case K_LEFT:  if (row < 0) tab = cyc(tab, -1, npages); else if (has_value(tab, row)) pages[tab]->change(row, -1); break;
    case K_RIGHT: if (row < 0) tab = cyc(tab, +1, npages); else if (has_value(tab, row)) pages[tab]->change(row, +1); break;
    case K_OK:    if (row < 0) row = 0; else if (row_enabled(tab, row)) pages[tab]->change(row, 0); break;
    case K_BACK:  open_ = false; break;
    case K_EXIT:  quit_req = true; break;                   /* Esc opens the menu, Esc again leaves the game */
    case K_TABPREV: tab = cyc(tab, -1, npages); row = 0; break;
    case K_TABNEXT: tab = cyc(tab, +1, npages); row = 0; break;
    }
    if (row >= nrows(tab)) row = nrows(tab) - 1;
    kb_moved = true;
}
void eng_ui_nav(char c)
{
    static const char keys[] = "udlrobpn";
    static const int code[] = { K_UP, K_DOWN, K_LEFT, K_RIGHT, K_OK, K_BACK, K_TABPREV, K_TABNEXT };
    const char *p = strchr(keys, c);
    if (p && *p) nav(code[p - keys]);
}

bool eng_ui_event(SDL_Event *e)
{
    if (!ctx) return false;
    for (int i = 0; i < nlayers; i++)                    /* a layer first (the chat box, the lobby window's keys) */
        if (layers[i]->event && layers[i]->event(e, open_)) return true;
    if (!open_) return false;
    if (input_cap_cb) {
        eng_pad_nav(&stick_nav, e); eng_pad_nav_wait(&stick_nav);   /* the push that is bound is not the menu's Left as well */
        if (input_cap_cb(e, cap_u)) input_cap_cb = NULL;
        return true;
    }
    if (cap_cb) {                                        /* the next key is the new binding */
        if (e->type == SDL_KEYDOWN && !e->key.repeat) {
            void (*cb)(SDL_Scancode, void *) = cap_cb; cap_cb = NULL;
            cb(e->key.keysym.scancode == SDL_SCANCODE_ESCAPE ? SDL_SCANCODE_UNKNOWN : e->key.keysym.scancode, cap_u);
        } else if (e->type == SDL_CONTROLLERBUTTONDOWN && e->cbutton.button == SDL_CONTROLLER_BUTTON_B) {
            void (*cb)(SDL_Scancode, void *) = cap_cb; cap_cb = NULL;
            cb(SDL_SCANCODE_UNKNOWN, cap_u);
        }
        return true;
    }
    int k = -1;
    if (layer_modal()) {                                 /* a layer's window has the keyboard: only the mouse goes on to Nuklear */
        if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP && e->type != SDL_TEXTINPUT && e->type != SDL_CONTROLLERBUTTONDOWN) nkc_event(e);
        return true;
    }
    if (e->type == SDL_KEYDOWN) {
        const bool rep = e->key.repeat;                  /* held arrows repeat; the rest do not */
        switch (e->key.keysym.scancode) {
        case SDL_SCANCODE_UP: k = K_UP; break;
        case SDL_SCANCODE_DOWN: k = K_DOWN; break;
        case SDL_SCANCODE_LEFT: k = K_LEFT; break;
        case SDL_SCANCODE_RIGHT: k = K_RIGHT; break;
        case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: case SDL_SCANCODE_SPACE: if (!rep) k = K_OK; break;
        case SDL_SCANCODE_ESCAPE: case SDL_SCANCODE_BACKSPACE: if (!rep) k = K_BACK; break;   /* Esc closes the menu (our fork: never quits -- File > Exit does) */
        case SDL_SCANCODE_TAB: if (!rep) k = (e->key.keysym.mod & KMOD_SHIFT) ? K_TABPREV : K_TABNEXT; break;
        case SDL_SCANCODE_PAGEUP: if (!rep) k = K_TABPREV; break;
        case SDL_SCANCODE_PAGEDOWN: if (!rep) k = K_TABNEXT; break;
        default: break;
        }
    } else if (e->type == SDL_CONTROLLERBUTTONDOWN) {
        switch (e->cbutton.button) {
        case SDL_CONTROLLER_BUTTON_DPAD_UP: k = K_UP; break;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: k = K_DOWN; break;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: k = K_LEFT; break;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: k = K_RIGHT; break;
        case SDL_CONTROLLER_BUTTON_A: k = K_OK; break;
        case SDL_CONTROLLER_BUTTON_B: case SDL_CONTROLLER_BUTTON_START: case SDL_CONTROLLER_BUTTON_RIGHTSTICK: k = K_BACK; break;
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: k = K_TABPREV; break;
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: k = K_TABNEXT; break;
        default: break;
        }
    } else if (e->type == SDL_JOYHATMOTION && !SDL_GameControllerFromInstanceID(e->jhat.which)) {   /* raw sticks: the hat navigates
                                                         * (a game controller's D-pad is also its joystick's hat: one press, one step) */
        if (e->jhat.value & SDL_HAT_UP) k = K_UP; else if (e->jhat.value & SDL_HAT_DOWN) k = K_DOWN;
        else if (e->jhat.value & SDL_HAT_LEFT) k = K_LEFT; else if (e->jhat.value & SDL_HAT_RIGHT) k = K_RIGHT;
    }
    else if (e->type == SDL_CONTROLLERAXISMOTION) {      /* the LEFT STICK navigates as the d-pad does, one step per push (eng_stick.h) */
        static const int way[5] = { -1, K_UP, K_DOWN, K_LEFT, K_RIGHT };
        k = way[eng_pad_nav(&stick_nav, e)];
    }
    if (k >= 0) { nav(k); return true; }
    if (e->type == SDL_KEYDOWN || e->type == SDL_KEYUP) return true;   /* the game does not see keys while open */
    nkc_event(e);                                        /* mouse (a quick click held a frame: engine/eng_nk_click.h) */
    return true;
}

/* ---- drawing ---------------------------------------------------------------- */
static int note_count;
static void count_line(const char *fmt, ...) { (void)fmt; note_count++; }   /* a page's notes, counted (the dropdown's height) */
static void note_line(const char *fmt, ...)      /* what a page's notes() calls: one line under the rows */
{
    char b[160];
    va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    nk_label(ctx, b, NK_TEXT_LEFT);
}

static char hint_text[96]; static int hint_left;
void eng_ui_set_hint(const char *text, int frames) { snprintf(hint_text, sizeof hint_text, "%s", text ? text : ""); hint_left = frames; }

void eng_ui_draw_message(const char *const *lines, int n)
{
    if (!ctx || n <= 0) return;
    menu_fit();
    int ww, wh; nk_sdl_ui_size(uwin, &ww, &wh);
    const float w = 560 < ww - 16 ? 560.0f : (float)ww - 16, h = 24.0f + (float)n * 22;
    if (nk_begin(ctx, "linkwait", nk_rect(((float)ww - w) / 2, ((float)wh - h) / 2, w, h), NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_BORDER | NK_WINDOW_NO_INPUT)) {
        nk_layout_row_dynamic(ctx, 18, 1);
        for (int i = 0; i < n; i++) nk_label(ctx, lines[i], NK_TEXT_CENTERED);
    }
    nk_end(ctx);
    nk_sdl_render(NK_ANTI_ALIASING_ON);
}

void eng_ui_draw(bool *quit)
{
    if (quit_req && quit) *quit = true;
    if (!ctx) return;
    menu_fit();
    if (!open_) {                                    /* the menu-button hint (a pad has no Esc), for a few seconds after the start */
        int hw, hh; nk_sdl_ui_size(uwin, &hw, &hh);
        bool any = hint_left > 0 && hint_text[0];
        for (int i = 0; i < nlayers; i++) if (layers[i]->draw) { layers[i]->draw(ctx, hw, hh, false); any = true; }
        if (hint_left > 0 && hint_text[0]) {
            hint_left--;
            const float w = 440 < hw - 8 ? 440.0f : (float)hw - 8;
            if (nk_begin(ctx, "hint", nk_rect(((float)hw - w) / 2, (float)hh - 36 - link_lights_hint_lift(), w, 28), NK_WINDOW_NO_SCROLLBAR)) {
                nk_layout_row_dynamic(ctx, 18, 1);
                nk_label(ctx, hint_text, NK_TEXT_CENTERED);
            }
            nk_end(ctx);
        }
        any |= link_lights_nk(ctx, hw, hh);          /* the link lights (Network page), when on */
        if (any) nk_sdl_render(NK_ANTI_ALIASING_ON);
        return;
    }
    int ww, wh;
    if (new_on()) {
        ui_dump(); nk_sdl_ui_size(uwin, &ww, &wh); nue_draw((float)ww, (float)wh, link_host_on());
        for (int i = 0; i < nlayers; i++) if (layers[i]->draw) layers[i]->draw(ctx, ww, wh, true);
        nk_sdl_render(NK_ANTI_ALIASING_ON);
        return;
    }
    nk_sdl_ui_size(uwin, &ww, &wh);
    /* THE MENU BAR across the top of the window. The chosen page drops down under its title; on the keyboard the bar is the
     * row above the first row of the dropdown. */
    float title_w[MAXPAGES], title_x[MAXPAGES], x = 4;
    for (int t = 0; t < npages; t++) {
        title_w[t] = 30.0f + 9.0f * (float)strlen(PNAME(t));
        if (title_w[t] < 50) title_w[t] = 50;
        title_x[t] = x; x += title_w[t] + 4;
    }
    if (nk_begin(ctx, "menubar", nk_rect(0, 0, (float)ww, 28), NK_WINDOW_NO_SCROLLBAR)) {
        nk_menubar_begin(ctx);
        nk_layout_row_begin(ctx, NK_STATIC, 20, npages + 1);
        for (int t = 0; t < npages; t++) {
            nk_layout_row_push(ctx, title_w[t]);
            if (nk_select_label(ctx, PNAME(t), NK_TEXT_CENTERED, t == tab) && t != tab) { tab = t; row = 0; }
        }
        nk_layout_row_push(ctx, (float)ww - x - 8 > 60 ? (float)ww - x - 8 : 60);
        nk_label(ctx, row < 0 ? "<- Left/Right ->   Down: open   Esc: close" : "Arrows, Enter, Esc", NK_TEXT_RIGHT);
        nk_menubar_end(ctx);
    }
    nk_end(ctx);

    /* the dropdown: sized to its page, under its title, inside the window */
    ui_dump();
    const eng_ui_page *pg = pages[tab];
    const int n0 = nrows(tab);
    const float rh = pg->row_h > 0 ? pg->row_h : 26;
    const float lw = pg->label_w > 0 ? pg->label_w : 120;
    float nh = pg->notes ? (pg->notes_h > 0 ? pg->notes_h : 44) : 0;   /* the notes: their room, or more if there are more lines (they were cut) */
    if (pg->notes && pg != &page_display && pg != &page_audio) { note_count = 0; pg->notes(count_line); if (12 + 21 * note_count > nh) nh = 12 + 21 * note_count; }
    float dh = 48 + (n0 - (pg == &page_audio ? 1 : 0)) * (rh + 4) + (pg == &page_display ? 88 + 160 : nh);
    if (dh > wh - 34) dh = (float)wh - 34;
    float dw = (pg->drop_w > 0 ? pg->drop_w : 340) < ww - 8 ? (pg->drop_w > 0 ? pg->drop_w : 340) : (float)ww - 8;
    float dx = title_x[tab];
    if (dx + dw > ww - 4) dx = ww - 4 - dw;
    if (dx < 4) dx = 4;
    char dname[16]; snprintf(dname, sizeof dname, "drop%d", tab);   /* one window per page: its own size */
    const struct nk_rect r = nk_rect(dx, 30, dw, dh);

    if (nk_begin(ctx, dname, r, NK_WINDOW_BORDER)) {
        nk_window_set_bounds(ctx, dname, r);
        if (row < 0 && kb_moved) { nk_window_set_scroll(ctx, 0, 0); kb_moved = false; }

        /* the rows: [label][<][value][>]; the selected row is highlighted */
        for (int i = 0; i < n0; i++) {
            if (pg == &page_audio && aud_boxes(i)) continue;     /* the volume boxes: drawn under the rows (aud_notes) */
            char label[64], value[96];
            pg->text(i, label, sizeof label, value, sizeof value);
            const bool en = row_enabled(tab, i), val = has_value(tab, i);
            nk_layout_row_template_begin(ctx, rh);
            nk_layout_row_template_push_static(ctx, pg == &page_file ? 0 : lw);
            if (val) nk_layout_row_template_push_static(ctx, 24);
            nk_layout_row_template_push_dynamic(ctx);
            if (val) nk_layout_row_template_push_static(ctx, 24);
            nk_layout_row_template_end(ctx);
            if (!en) nk_widget_disable_begin(ctx);
            if (i == row && kb_moved) {                  /* scroll the selected row into view */
                const struct nk_rect b = nk_widget_bounds(ctx), c = nk_window_get_content_region(ctx);
                nk_uint sx = 0, sy = 0; nk_window_get_scroll(ctx, &sx, &sy);
                if (b.y < c.y) { float ny = (float)sy - (c.y - b.y) - 4; nk_window_set_scroll(ctx, sx, (nk_uint)(ny < 0 ? 0 : ny)); }
                else if (b.y + b.h > c.y + c.h) nk_window_set_scroll(ctx, sx, (nk_uint)(sy + (b.y + b.h - (c.y + c.h)) + 4));
                kb_moved = false;
            }
            if (nk_select_label(ctx, label, NK_TEXT_LEFT, i == row)) row = i;
            if (val && nk_button_symbol(ctx, NK_SYMBOL_TRIANGLE_LEFT)) { row = i; pg->change(i, -1); }
            if (is_audio(tab) && i > 0) {                /* a mixer row */
                int v = mixer->get(i - 1);
                if (nk_slider_int(ctx, 0, &v, mixer->max, 1) && v != mixer->get(i - 1)) mixer->set(i - 1, v);
            } else if (is_audio(tab) && i == 0) {        /* the volume is a slider too */
                int v = g_eng_disp.volume;
                if (nk_slider_int(ctx, 0, &v, 100, 1) && v != g_eng_disp.volume) eng_disp_set_volume(v);
            } else if (pg == &page_display && (i == D_BRIGHT || i == D_CONTRAST)) {
                const int old = i == D_BRIGHT ? g_eng_disp.brightness : g_eng_disp.contrast;
                int v = old;
                if (nk_slider_int(ctx, -50, &v, 50, 1) && v != old) (i == D_BRIGHT ? eng_disp_set_brightness : eng_disp_set_contrast)(v);
            } else if (eng_nk_button_sel(ctx, value[0] ? value : label, pg == &page_file && i == row)) { row = i; pg->change(i, 0); }
            if (val && nk_button_symbol(ctx, NK_SYMBOL_TRIANGLE_RIGHT)) { row = i; pg->change(i, +1); }
            if (!en) nk_widget_disable_end(ctx);
        }
        if (pg->notes) { nk_layout_row_dynamic(ctx, 18, 1); pg->notes(note_line); }
    }
    nk_end(ctx);
    for (int i = 0; i < nlayers; i++) if (layers[i]->draw) layers[i]->draw(ctx, ww, wh, true);   /* on top of the menu */

    nk_sdl_render(NK_ANTI_ALIASING_ON);        /* scales window units to the drawable itself */
}
