/* eng_ui_size.h -- HOW BIG THE MENUS ARE (Display > Menu size), for every Nuklear menu here (engine/eng_ui.c, raverace/src/rr_ui.c, src/ui_menu.c and
 * System 23's own copy). Include AFTER nuklear_sdl_gl2.h, one copy per menu.
 *
 * The menus are laid out in pixels, so on a 4K screen they came out half the size they are at 1080. They are now laid out in a window that many times
 * smaller (nk_sdl_ui_size in place of SDL_GetWindowSize) and drawn that much bigger, the letters from a font made at the bigger size, so they stay
 * sharp. Automatic: the size they have at 1080 lines, in half steps, never smaller than before; and never so big that a page does not fit. */
#ifndef ENG_UI_SIZE_H
#define ENG_UI_SIZE_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define UIS_N 5
static const float uis_step[UIS_N] = { 1, 1.5f, 2, 2.5f, 3 };
static struct nk_font *uis_face[UIS_N];
static int uis_now = -1;                                /* the step in use */
/* the setting: 0 automatic, else 1..UIS_N; in the settings file auto | 100 | 150 | 200 | 250 | 300 */
static inline int uis_parse(const char *s) { const int p = s ? atoi(s) : 0; for (int i = 0; i < UIS_N; i++) if (p == (int)(uis_step[i] * 100)) return i + 1; return 0; }
static inline const char *uis_value(int set) { static char b[8]; if (set < 1 || set > UIS_N) return "auto"; snprintf(b, sizeof b, "%d", (int)(uis_step[set - 1] * 100)); return b; }
static inline int uis_pick(int set, int w, int h)       /* the step for a window this size */
{
    int i = set - 1; if (set < 1 || set > UIS_N) { i = (int)((float)h / 540 + 0.5f) - 2; if (i < 0) i = 0; if (i >= UIS_N) i = UIS_N - 1; }
    while (i > 0 && ((float)w / uis_step[i] < 640 || (float)h / uis_step[i] < 480)) i--;
    return i;
}
static inline void uis_text(int set, char *v, size_t n)
{
    const int pc = (int)(uis_step[uis_now < 0 ? 0 : uis_now] * 100);
    if (set < 1 || set > UIS_N) snprintf(v, n, "Automatic (%d%%)", pc);
    else if (pc != (int)(uis_step[set - 1] * 100)) snprintf(v, n, "%s%% (%d%% fits)", uis_value(set), pc);
    else snprintf(v, n, "%d%%", pc);
}
/* the letters at each size: inside nk_sdl_font_stash_begin / _end. px: their height in the menu, dpi: drawable pixels per window unit */
static inline void uis_bake(struct nk_font_atlas *atlas, float px, float dpi)
{
    struct nk_font_config cfg = nk_font_config(0);
    for (int i = 0; i < UIS_N; i++) uis_face[i] = nk_font_atlas_add_default(atlas, px * dpi * uis_step[i], &cfg);
}
static inline void uis_baked(float px) { for (int i = 0; i < UIS_N; i++) uis_face[i]->handle.height = px; }      /* after _end */
/* before every drawing of the menu */
static inline void uis_fit(struct nk_context *c, SDL_Window *win, int set)
{
    int w, h; SDL_GetWindowSize(win, &w, &h); const int i = uis_pick(set, w, h);
    if (i == uis_now) return;
    uis_now = i; nk_sdl_scale = uis_step[i]; nk_style_set_font(c, &uis_face[i]->handle);
}
#endif
