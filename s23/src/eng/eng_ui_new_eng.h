/* eng_ui_new_eng.h -- the new menu (eng_ui_new.h) over the pages of eng_ui.c: part of that file, System 23's copy too.
 * That file gives NU_BAR(r, at), its own sliders, and NU_BOXES(r), is this the Audio page's row of volume boxes */
static int new_style = -1;                              /* Display > Menu style: 1 new, 0 classic */
static bool new_on(void) { if (new_style < 0) { const char *v = eng_cfg_get("menu_style"); new_style = !(v && !strcmp(v, "classic")); } return new_style; }
static void new_set(int on) { new_style = on != 0; eng_cfg_set("menu_style", new_style ? "new" : "classic"); }
static bool nue_boxes(int r) { return pages[tab] == &page_audio && NU_BOXES(r); }      /* the four volume boxes, a row here: Left / Right pick, Enter sets */
static bool nue_tab(int i, const char **name, bool *cur) { if (i < 0 || i >= npages) return false; *name = PNAME(i); *cur = i == tab; return true; }
static void nue_pick(int i) { if (i >= 0 && i < npages) { tab = i; row = 0; } }
static int nue_rows(void) { return nrows(tab); }
static int nue_sel(void) { return row; }
static void nue_choose(int r) { row = r; }
static bool nue_row(int r, char *l, size_t ln, char *v, size_t vn, bool *val, bool *on)
{
    if (r < 0 || r >= nrows(tab)) return false;
    pages[tab]->text(r, l, ln, v, vn); *on = row_enabled(tab, r); *val = has_value(tab, r);
    if (nue_boxes(r)) { snprintf(l, ln, "Quick volume"); snprintf(v, vn, "%s", eng_vol_box_name[eng_vol_box_at]); *val = true; }
    return true;
}
static void nue_press(int r, int dir) { if (r >= 0 && r < nrows(tab)) pages[tab]->change(r, dir); }
static float nue_bar(int r, float at) { return NU_BAR(r, at); }
static void nue_notes(void (*line)(const char *fmt, ...)) { const eng_ui_page *p = pages[tab]; if (p->notes && p != &page_display && p != &page_audio) p->notes(line); }
static void nue_draw(float W, float H, bool goes_on)
{
    static nu_menu m = { NULL, false, NULL, nue_tab, nue_pick, nue_rows, nue_sel, nue_choose, nue_row, nue_press, nue_bar, nue_notes, NULL }; m.game = game_name; m.goes_on = goes_on;
    m.taking = !eng_ui_capturing() ? NULL : !strcmp(PNAME(tab), "Network") ? "Type the address, then press Enter" : "Press the new key or button";
    if (!nue_boxes(row)) { eng_vol_box_fresh = true; for (int k = 0; k < 4; k++) if (eng_vol_box_val[k] == g_eng_disp.volume) eng_vol_box_at = k; }
    nu_draw(ctx, uwin, &m, W, H); kb_moved = false;
}
