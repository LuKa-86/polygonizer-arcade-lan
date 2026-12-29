/* eng_ui_new.h -- THE NEW MENU, the drawing of it, for every menu here. Drawn inside the
 * game's own window, over the game: its logo and the pages across the top, the rows in one to three columns, what the chosen row does along the
 * bottom. It asks its menu what there is (nu_menu) and tells it what was clicked; the keys and the pad stay the menu's own. Used by engine/eng_ui.c and
 * System 23's copy (through eng_ui_new_eng.h) and by raverace/src/rr_ui.c. Include after the toolkit (nuklear_sdl_gl2.h) and eng_ui_size.h.
 * The menu itself is the same blue in every game; only the line under the logo has the colour of the game's series. The chosen row is marked by its
 * outline and a bar as well, never by colour alone. Display > Menu style puts the classic menu back. */
#ifndef ENG_UI_NEW_H
#define ENG_UI_NEW_H
#include <math.h>
#include <stdarg.h>
typedef struct {
    const char *game;                                   /* its name: shown when there is no logo.bmp */
    bool goes_on;                                       /* the game plays on behind the menu (linked): more of it is left in view */
    const char *taking;                                 /* waiting for a key: what to say; NULL not */
    bool (*tab)(int i, const char **name, bool *cur); void (*pick)(int i);
    int (*rows)(void), (*sel)(void); void (*choose)(int r);
    bool (*row)(int r, char *l, size_t ln, char *v, size_t vn, bool *val, bool *on);      /* val: Left / Right change it */
    void (*press)(int r, int dir);                      /* a click: -1 / +1 on its arrows, 0 on the row */
    float (*bar)(int r, float at);                      /* a slider: where it is, 0..1; -1 it has none; at >= 0 puts it there. May be NULL */
    void (*notes)(void (*line)(const char *fmt, ...));  /* lines under the rows. May be NULL */
    void (*help)(char *what, size_t wn, char *more, size_t mn);      /* the chosen row's own help; left empty: its name, and nu_help(). May be NULL */
} nu_menu;
static struct nk_font *nu_size[2][3];                   /* plain and bold, each at three sizes: letters are drawn from the nearest one above, sharp from a small window to 4K */
static void nu_fonts(struct nk_font_atlas *a)           /* inside the font stash */
{
    static const char *const ff[2] = { "C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/segoeuib.ttf" }; static const float px[3] = { 22, 44, 96 };
    for (int i = 0; i < 2; i++) { FILE *f = fopen(ff[i], "rb"); if (f) fclose(f); for (int k = 0; k < 3; k++) nu_size[i][k] = f ? nk_font_atlas_add_from_file(a, ff[i], px[k], NULL) : nk_font_atlas_add_default(a, k == 0 ? 26 : k == 1 ? 39 : 78, NULL); }
}
static struct nk_color nu_accent(const char *g)         /* the colour of its series */
{
    static const struct { const char *g; unsigned c; } t[] = {
        { "Time Crisis", 0xF08A24 }, { "Crisis Zone", 0xF08A24 }, { "Ridge Racer", 0xE23B30 }, { "Rave Racer", 0xE23B30 }, { "Ace Driver", 0xF2C81E }, { "Alpine", 0x7FD4F2 }, { "Final Furlong", 0x3DB65A }, { "Winning Run", 0xF0F2F8 },
        { "Air Combat", 0x4EA6F0 }, { "Cyber", 0xA867F0 }, { "Solvalou", 0x4FC9B0 }, { "Starblade", 0xC9D2E0 }, { "Tokyo Wars", 0x9DB04A }, { "Aqua Jet", 0x25C0D8 }, { "Rapid River", 0x25C0D8 }, { "Angler King", 0x25C0D8 }, { "Armadillo", 0xE8A13C },
        { "Dirt Dash", 0xC98A4B }, { "Motocross", 0xC98A4B }, { "Downhill", 0x8CC63F }, { "500 GP", 0xE6E03A }, { "Gunmen", 0xD0713A }, { "Panic Park", 0xF26CB0 }, { "Race On", 0xF2C81E }, { "Driver's Eyes", 0xF26A3A }, { "Prop Cycle", 0xF26A3A } };
    unsigned c = 0x1C6CE2; for (size_t i = 0; i < sizeof t / sizeof *t; i++) if (!strncmp(g, t[i].g, strlen(t[i].g))) { c = t[i].c; break; }
    return nk_rgb((int)(c >> 16 & 255), (int)(c >> 8 & 255), (int)(c & 255));
}
/* what a row does, by its name (the start of it is enough, the first that fits): one line for every game that has the row; "" none */
static const char *nu_help(const char *l)
{
    static const struct { const char *l, *h; } t[] = {
        { "Resume", "Back to the game." },
        { "Save state", "Keeps this exact moment. There is one slot: a new save replaces the last." },
        { "Load state", "Goes back to the moment you saved." },
        { "Restart all cabinets", "Starts every linked cabinet again, this one too." },
        { "Restart", "Starts the game again from power-on." },
        { "Exit", "Closes the game." },
        { "Widescreen HUD", "Where the score and gauges sit when widescreen is on." },
        { "Widescreen outside matches", "What a wide screen shows between matches." },
        { "Widescreen", "Fills a wide screen with more of the scene. Off is the arcade's 4:3 picture." },
        { "Window mode", "In a window, or full screen." },
        { "Window size", "How big the window is." },
        { "Resolution", "How finely the 3D is drawn. Higher is sharper; lower it if the game is slow." },
        { "Aspect ratio", "The shape of the picture when widescreen is off." },
        { "Scaling", "How the picture is stretched to the window: smooth, or sharp pixels." },
        { "Frame rate", "Pictures drawn each second. The game always runs at the arcade's speed." },
        { "Frame timing", "New is the smoother one. Try the other if the picture stutters." },
        { "3D texture filter", "Smooths the textures. Off is the arcade's blocky look." },
        { "Anisotropic filter", "Keeps slanted surfaces sharp. Needs a trilinear texture filter." },
        { "Effects volume", "How loud the effects are." },
        { "Effects", "Smooths dust, smoke, spray and sparks." },
        { "Brightness", "Lighter or darker." },
        { "Contrast", "Stronger or softer." },
        { "Menu size", "This menu fits the screen by itself. The classic one uses this setting." },
        { "Menu style", "This menu, or the classic one." },
        { "Crosshair image", "Your own pictures: PNG files in the game's crosshairs folder." },
        { "Crosshair (FPS)", "Shows the aim when the mouse turns you." },
        { "Crosshair", "Shows where you are aiming." },
        { "Draw distance", "How far ahead the track is drawn. Further is prettier but heavier; lower it if the game stutters." },
        { "Motion smoothing", "Adds pictures in between, for screens faster than 60." },
        { "Depth", "How the game decides which surface is in front." },
        { "Arcade gamma", "How much of the arcade board's own colour curve is used." },
        { "Gamma", "Makes the middle tones lighter or darker." },
        { "Wide sides", "What fills the sides in widescreen." },
        { "Quick volume", "Left and Right pick one, Enter sets it." },
        { "Volume", "How loud the game is." },
        { "Music volume", "How loud the music is." },
        { "Voice volume", "How loud the voices are." },
        { "Front speakers", "The cabinet's front speakers." },
        { "Bodysonic", "The shaker in the cabinet's seat, played as sound." },
        { "Tank speaker", "The speaker in the cabinet's body." },
        { "Road speaker", "The cabinet's speaker for the road." },
        { "Test mode", "The arcade machine's own test menu." },
        { "Test switch", "The switch that opens the arcade machine's own test menu." },
        { "Service button", "The button inside the cabinet: a free credit." },
        { "Gun shot flash", "The white flash at each shot. A real light gun needs it; off is easier on the eyes." },
        { "Gun border", "A border round the picture for guns that look for one, such as the Sinden." },
        { "Pad / keys aim speed", "How fast the aim moves with a pad or the keys." },
        { "Aim speed", "How fast the aim moves with a stick or the keys." },
        { "Pad aim deadzone", "How far the stick moves before the aim does. Raise it if the aim drifts." },
        { "Pad rumble on recoil", "The pad shakes with each shot." },
        { "Pad rumble", "Everything shakes the pad, road and all, or only crashes and hard landings." },
        { "Recoil outputs", "Tells a gun's recoil program (Hook of the Reaper) about each shot." },
        { "Lamp outputs", "Sends the cabinet's lamps out as well." },
        { "Force feedback", "How strongly the wheel or pad pushes back." },
        { "FFB direction", "Turn it round if the wheel pulls the wrong way." },
        { "FFB centering", "How strongly the wheel returns to the middle." },
        { "FFB road effects", "How much of the road you feel." },
        { "FFB keep-alive", "Wakes the wheel every second, for wheels that go quiet." },
        { "Stick steering", "How sharply a pad's stick steers." },
        { "Stick turn speed", "How quickly the steering follows the stick." },
        { "More ways to play", "Closes the game and shows its other ways to play: party, linked cabinets, windows." },
        { "Centre the sticks", "If a game moves by itself: let go of both sticks, then press Enter. Left undoes it. It counts for every game." },
        { "Deadzone, all games", "How far a stick must move before any game notices. Raise it for a worn controller." },
        { "Stick deadzone", "How far a stick moves before it counts. Raise it if the game drifts by itself." },
        { "Trackball / mouse sensitivity", "How far one roll or mouse move goes." },
        { "Trackball orientation", "Which way round the trackball is fitted." },
        { "Keys / pad steering", "How strongly the keys and a pad steer." },
        { "Keys / pad smoothing", "Smooths what the keys and a pad do." },
        { "Pad / keys: invert", "Turns this direction round." },
        { "Mouse / trackball: invert", "Turns this direction round." },
        { "Swap stick axes", "For a stick whose directions are crossed over." },
        { "Pad stick layout", "What each of the pad's sticks does." },
        { "Pad stick deadzone", "How far the stick moves before it counts. Raise it if the game drifts by itself." },
        { "Pad steering curve", "Higher is finer near the middle." },
        { "Touchpad / wheel: forward is", "Which way of scrolling runs forward." },
        { "Racing wheel (optional)", "Enter, then turn the wheel or press the pedal. Left clears it." },
        { "Mouse moves the stick", "The mouse as the flight stick, or only for its buttons." },
        { "Reset", "Puts every key, button and axis back as delivered." },
        { "Link play", "Plays with other cabinets on your network." },
        { "This cabinet", "This one's own number. Each cabinet needs a different one." },
        { "Cabinets in set", "How many cabinets are linked." },
        { "Find others", "How this cabinet finds the others." },
        { "Start-up wait", "How long to wait at the start for cabinets that are not on yet." },
        { "Link lights", "Small lights that show which cabinets this one can hear." },
        { "If link is lost", "What to do when another cabinet goes quiet during play." },
        { "Find cabinets", "Looks on the network and lists the cabinets it finds." },
        { "Network delay", "For cabinets joined over a slower network." },
        { "Time limit", "As the arcade, or play without the clock." },
        { "Screen shape", "Bends the picture like the cabinet's own screen." },
        { "Shape strength", "How strongly the picture is bent." },
        { "Screen filter", "Makes the picture look like an old picture tube." },
        { "Glass glare", "A soft reflection on the glass." },
        { "Mouse pointer", "Shows the pointer over the game or hides it." },
        { "Start lamp", "Shows the cabinet's start lamp on the screen." },
        { "Side artwork", "Fills the bars beside the picture: a pattern, or your own PNG from the bezels folder beside the launcher." },
        { "Cabinet lights", "Shows the cabinet's own lamps as light round the picture, where the game drives them." },
        { "Photo mode", "Holds the picture still so you can move, zoom and tilt it, pick a look and save it to the photos folder." },
        { "Lamp flashes", "Shows the cabinet's lamps on the screen." },
        { "Light bar", "Shows the cabinet's light bar on the screen." },
        { "Overhead panel", "Shows the panel above the cabinet's screen." },
        { "Vibration", "The pad shakes when the cabinet would." },
        { "English", "The game's Japanese captions in English." },
        { "NamCam photo", "Your picture from a webcam, as the cabinet took it." },
        { "Boot notice", "The notice shown when the machine is switched on." },
        { "Controls", "How the mouse and the keys work." },
        { "Mouse sensitivity", "How fast the mouse turns you." },
        { "Mouse travel", "How far the mouse moves from one end of the lever to the other." },
        { "Swap mice", "Which mouse is player 1." },
        { "Stick mode", "How a pad's stick works the lever." },
        { "Stick speed", "How fast the lever follows the stick." },
        { "Mouse buttons", "What the mouse buttons do." },
        { "See-through graphics", "How the board's dotted see-through parts look." },
        { "Gallop, held", "How hard you gallop while the button is held." },
        { "Riding graph", "A small graph of your speed and the other riders'." },
        { "Distant riders", "How finely riders far away are drawn. Less is faster." },
        { "Record input", "Keeps what you press, so a fault can be replayed exactly." },
        { "Free play", "Plays without coins." },
        { "3D frame rate", "How often the 3D picture changes." },
        { "Screen type", "The kind of screen the picture is shown on." },
        { "Strength", "How strongly the screen type shows." },
        { "Scan lines", "The dark gaps between a picture tube's lines." },
        { "Phosphor pattern", "The red, green and blue dots a picture tube is made of." },
        { "Curved glass", "The bulge of the glass. Light guns aim best with it off." },
        { "Softness", "How soft the picture is." },
        { "Glow", "Bright things light up what is round them." },
        { "Colour fringes", "Red and blue slightly out of place towards the edges." },
        { "Dark corners", "The picture darker towards the corners." },
        { "Glass reflection", "A faint reflection of the room." },
        { "Curved screen", "Bends the picture like the cabinet's own screen." },
        { "CRT filter", "Makes the picture look like an old picture tube." },
        { "Screen joins", "The bar where two screens meet." },
        { "Car", "Which car this cabinet drives." },
        { "Mouse speed", "How the mouse moves the aim." },
        { "Text", "The game's words in English, or as the Japanese original." } };
    for (size_t i = 0; i < sizeof t / sizeof *t; i++) if (!strncmp(l, t[i].l, strlen(t[i].l))) return t[i].h;
    return "";
}
static struct nk_user_font nu_f[400]; static int nu_nf;
static void nu_put(struct nk_command_buffer *c, struct nk_rect r, const char *s, int bold, float h, int align, struct nk_color col)      /* shrunk to its box when it must; -1 left, 0 middle, 1 right */
{
    if (nu_nf >= 400 || !*s) return;
    struct nk_user_font *u = &nu_f[nu_nf++]; const int n = (int)strlen(s); *u = nu_size[bold][1]->handle; float w = u->width(u->userdata, h, s, n);
    if (w > r.w) { const float k = r.w / w; h *= k < 0.55f ? 0.55f : k; }
    { static int chk = -1; if (chk < 0) chk = getenv("ENG_UI_CHECK") != NULL;      /* ENG_UI_CHECK=1 (tests): each text that gets small (under 0.7) or does not fit even so, once, to the log */
      if (chk && w * 0.7f > r.w) { static char seen[200][40]; static int n; int i = 0; while (i < n && strncmp(seen[i], s, 39)) i++; if (i == n && n < 200) { snprintf(seen[n++], 40, "%s", s); fprintf(stderr, "[MENU] %s: \"%s\" (%.2f)\n", w * 0.55f > r.w ? "CUT" : "small", s, r.w / w); fflush(stderr); } } }
    { const float p = h * nk_sdl_scale; *u = nu_size[bold][p <= 24 ? 0 : p <= 50 ? 1 : 2]->handle; } u->height = h; w = u->width(u->userdata, h, s, n);
    const float x = align < 0 ? r.x : align > 0 ? r.x + r.w - w : r.x + (r.w - w) / 2;
    nk_draw_text(c, nk_rect(x < r.x ? r.x : x, r.y + (r.h - h) / 2, r.w, h), s, n, u, nk_rgba(0, 0, 0, 0), col);
}
static GLuint nu_logo_tex; static float nu_logo_shape;    /* logo.bmp beside the game (the launcher's), its width over its height; 0 none */
static void nu_logo(void)
{
    static bool tried; if (tried) return; tried = true;
    char p[1200]; char *b = SDL_GetBasePath(); snprintf(p, sizeof p, "%slogo.bmp", b ? b : ""); SDL_free(b);
    SDL_Surface *s = SDL_LoadBMP(p), *q = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0) : NULL; SDL_FreeSurface(s); if (!q) return;
    int x0 = q->w, x1 = -1, y0 = q->h, y1 = -1; const uint8_t *px = q->pixels;      /* without its empty margin */
    for (int y = 0; y < q->h; y++) for (int x = 0; x < q->w; x++) if (px[y * q->pitch + x * 4 + 3] > 24) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
    if (x1 > x0 && y1 > y0) {
        const int w = x1 - x0 + 1, h = y1 - y0 + 1; glGenTextures(1, &nu_logo_tex); glBindTexture(GL_TEXTURE_2D, nu_logo_tex);
        glTexParameteri(GL_TEXTURE_2D, 0x8191, GL_TRUE);     /* GL_GENERATE_MIPMAP */
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, 0x2703); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        uint8_t *t = malloc((size_t)w * (size_t)h * 4);
        if (t) { for (int y = 0; y < h; y++) memcpy(t + (size_t)y * (size_t)w * 4, px + (y + y0) * q->pitch + x0 * 4, (size_t)w * 4); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, t); free(t); nu_logo_shape = (float)w / (float)h; }
    }
    SDL_FreeSurface(q);
}
static char nu_note[14][180]; static int nu_nn;
static void nu_line(const char *fmt, ...) { if (nu_nn < 14) { va_list ap; va_start(ap, fmt); vsnprintf(nu_note[nu_nn], sizeof nu_note[0], fmt, ap); va_end(ap); if (nu_note[nu_nn][strspn(nu_note[nu_nn], " ")]) nu_nn++; } }
/* a row as shown: "[###---] 1.00" becomes a bar and a number, "Brightness +5" a name and a value */
static bool nu_get(const nu_menu *m, int i, char *l, size_t ln, char *v, size_t vn, bool *val, bool *on, float *bar)
{
    *l = *v = 0; if (!m->row(i, l, ln, v, vn, val, on)) return false; *bar = m->bar ? m->bar(i, -1) : -1;
    if (*v == '[' && strchr(v, ']')) { int a = 0, n = 0; const char *p = v + 1; for (; *p && *p != ']'; p++) { a += *p == '#'; n++; } if (n) *bar = (float)a / (float)n; p++; while (*p == ' ') p++; memmove(v, p, strlen(p) + 1); }
    if (!*v && *bar >= 0) { const size_t k = strcspn(l, "+-"); if (l[k]) { snprintf(v, vn, "%s", l + k); l[k] = 0; if (!strcmp(v, "+0")) snprintf(v, vn, "0"); } }
    size_t k = strlen(l); while (k && l[k - 1] == ' ') l[--k] = 0; return true;
}
/* another window (a lobby, the chat) lies over the menu where the mouse is: the click is that one's. (nk_item_is_any_active() counts the menu itself: no click ever worked) */
static bool nu_covered(void)
{
    for (const struct nk_window *w = ctx->begin; w; w = w->next)
        if (w != ctx->current && !(w->flags & (NK_WINDOW_HIDDEN | NK_WINDOW_NO_INPUT)) && nk_input_is_mouse_hovering_rect(&ctx->input, w->bounds)) return true;
    return false;
}
/* ENG_UI_CLICKS=<n>:<x>,<y>;... TEST: a mouse click at the menu's n-th drawing, at that part (0..1) of the window; where it landed goes to the log */
static void nu_clicks(const nu_menu *m, SDL_Window *win)
{
    static const char *e; static int n = -1; if (n < 0) e = getenv("ENG_UI_CLICKS"); n++; if (!e) return; int at, ww, wh; float x, y; SDL_GetWindowSize(win, &ww, &wh);
    for (const char *p = e; p && *p; p = strchr(p, ';') ? strchr(p, ';') + 1 : NULL) if (sscanf(p, "%d:%f,%f", &at, &x, &y) == 3) {
        if (n == at + 10) { char l[160] = "", v[200] = ""; const char *t = "?"; bool a, b, cur = false; float q = -1; for (int i = 0; !cur && m->tab(i, &t, &cur); i++) { } if (m->sel() >= 0) nu_get(m, m->sel(), l, sizeof l, v, sizeof v, &a, &b, &q); fprintf(stderr, "[MENU] click %.3f,%.3f -> %s, row %d: %s = %s (bar %.2f)\n", x, y, t, m->sel(), l, v, q); fflush(stderr); }
        if (at != n) continue;
        SDL_Event k = { 0 }; k.type = SDL_MOUSEMOTION; k.motion.windowID = SDL_GetWindowID(win); k.motion.x = (int)(x * (float)ww); k.motion.y = (int)(y * (float)wh); SDL_PushEvent(&k);
        SDL_Event b = { 0 }; b.type = SDL_MOUSEBUTTONDOWN; b.button.windowID = k.motion.windowID; b.button.button = SDL_BUTTON_LEFT; b.button.state = SDL_PRESSED; b.button.clicks = 1; b.button.x = k.motion.x; b.button.y = k.motion.y; SDL_PushEvent(&b);
        b.type = SDL_MOUSEBUTTONUP; b.button.state = SDL_RELEASED; SDL_PushEvent(&b); }
}
/* a one-line message over the game while the menu is closed, in the menu's own look; it fades in and out. `left` = the frames it still has */
static void nu_hint(struct nk_context *ctx, float W, float H, const char *s, int left, float lift)
{
    static char was[96]; static int age, prev, peak; if (left >= prev) peak = left; prev = left;      /* (one renewed every frame, the screen-mode countdown, never fades) */
    if (strncmp(was, s, sizeof was - 1)) { snprintf(was, sizeof was, "%s", s); age = 0; } age++;
    const float in = age < 12 && peak > 60 ? (float)age / 12 : 1.0f, out = left < 30 && peak > 60 ? (float)left / 30 : 1.0f, a = in < out ? in : out;
    const float h = H * 0.058f, fh = h * 0.46f; nu_nf = 0; if (!nu_size[1][1]) return;
    const struct nk_user_font *f = &nu_size[1][1]->handle; float w = f->width(f->userdata, fh, s, (int)strlen(s)) + h * 1.5f; if (w > W * 0.94f) w = W * 0.94f;
    const struct nk_rect r = nk_rect((W - w) / 2, H - h - H * 0.035f - lift, w, h);
    const struct nk_style_item keep = ctx->style.window.fixed_background; const struct nk_vec2 pad0 = ctx->style.window.padding;
    ctx->style.window.fixed_background = nk_style_item_color(nk_rgba(0, 0, 0, 0)); ctx->style.window.padding = nk_vec2(0, 0);
    if (nk_begin(ctx, "hint", r, NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_BACKGROUND | NK_WINDOW_NO_INPUT)) {
        nk_window_set_bounds(ctx, "hint", r); struct nk_command_buffer *c = nk_window_get_canvas(ctx);
        nk_fill_rect(c, r, h * 0.16f, nk_rgba(16, 20, 30, (int)(232 * a))); nk_fill_rect(c, nk_rect(r.x, r.y + h * 0.2f, h * 0.09f, h * 0.6f), h * 0.04f, nk_rgba(255, 214, 64, (int)(255 * a)));
        nu_put(c, nk_rect(r.x + h * 0.5f, r.y, w - h, h), s, 1, fh, 0, nk_rgba(240, 242, 248, (int)(255 * a)));
    }
    nk_end(ctx); ctx->style.window.fixed_background = keep; ctx->style.window.padding = pad0;
}
/* the whole menu, W x H menu units */
static void nu_draw(struct nk_context *ctx, SDL_Window *win, const nu_menu *q, float W, float H)
{
    const struct nk_color WHITE = nk_rgb(240, 242, 248), DIM = nk_rgb(176, 184, 202), GOLD = nk_rgb(255, 214, 64), BLUE = nk_rgb(24, 98, 212), CARD = nk_rgb(28, 35, 52), HOVER = nk_rgb(46, 56, 80), OFF = nk_rgb(138, 146, 164), BASE = nk_rgba(16, 20, 30, 240);
    const struct nk_style_item keep = ctx->style.window.fixed_background; const struct nk_vec2 pad0 = ctx->style.window.padding;
    ph_menu = true;
    if (ph_on) {                                        /* photo mode (eng_frame.h): only its line */
        char b[200]; ph_line(b, sizeof b); nu_nf = 0; ctx->style.window.fixed_background = nk_style_item_color(nk_rgba(6, 8, 14, 200)); ctx->style.window.padding = nk_vec2(0, 0);
        if (nk_begin(ctx, "photo", nk_rect(0, H * 0.95f, W, H * 0.05f), NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_BACKGROUND)) nu_put(nk_window_get_canvas(ctx), nk_rect(W * 0.02f, H * 0.955f, W * 0.96f, H * 0.04f), b, 0, H * 0.026f, 0, WHITE);
        nk_end(ctx); ctx->style.window.fixed_background = keep; ctx->style.window.padding = pad0; return;
    }
    bool clear = false; { const char *pn; bool pc; for (int t = 0; q->tab(t, &pn, &pc); t++) if (pc && !strcmp(pn, "Screen")) clear = true; }      /* the Screen page: the game in full view, to see what each choice does */
    nu_clicks(q, win); nu_logo(); nu_nf = 0; ctx->style.window.fixed_background = nk_style_item_color(nk_rgba(6, 8, 14, clear ? 0 : q->goes_on ? 150 : 222)); ctx->style.window.padding = nk_vec2(0, 0);
    if (nk_begin(ctx, "newmenu", nk_rect(0, 0, W, H), NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_BACKGROUND)) {
        nk_window_set_bounds(ctx, "newmenu", nk_rect(0, 0, W, H));
        struct nk_command_buffer *c = nk_window_get_canvas(ctx); const struct nk_input *in = &ctx->input; const bool click = nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT) && !q->taking && !nu_covered();
        const float m = H * 0.018f, head = H * 0.105f, helph = H * 0.140f, rnd = H * 0.008f, wide = W > H * 2 ? H * 2 : W, X = (W - wide) / 2;      /* on a very wide screen it stays in the middle */
        char l[200], v[240]; const char *name; bool cur, val, on; float bar; bool moved = false; const int sel = q->sel(), n = q->rows();
        /* the logo and the pages */
        nk_fill_rect(c, nk_rect(0, 0, W, head), 0, BASE); nk_fill_rect(c, nk_rect(0, head, W, H * 0.005f), 0, nu_accent(q->game));
        float lw = wide * 0.20f; const float lh = head - 1.4f * m;
        if (nu_logo_shape > 0) { float w = lh * nu_logo_shape, h = lh; if (w > lw) { w = lw; h = w / nu_logo_shape; } const struct nk_image im = nk_image_id((int)nu_logo_tex); nk_draw_image(c, nk_rect(X + m, (head - h) / 2, w, h), &im, nk_rgb(255, 255, 255)); lw = w; }
        else nu_put(c, nk_rect(X + m, 0, lw, head), q->game, 1, head * 0.4f, -1, WHITE);
        int nt = 0; while (q->tab(nt, &name, &cur)) nt++;
        const float tx = X + lw + 3 * m; float tw = (X + wide - m - tx) / (float)(nt ? nt : 1); if (tw > H * 0.26f) tw = H * 0.26f;
        for (int t = 0; t < nt; t++) {
            q->tab(t, &name, &cur); if (!strcmp(name, q->game) || strlen(name) > 12) name = "Game";      /* (a page named after the game: the logo says which) */
            const struct nk_rect r = nk_rect(X + wide - m - tw * (float)(nt - t) + m * 0.4f, head * 0.2f, tw - m * 0.4f, head * 0.6f); const bool hov = nk_input_is_mouse_hovering_rect(in, r);
            nk_fill_rect(c, r, rnd, cur ? BLUE : hov ? HOVER : CARD); nu_put(c, nk_rect(r.x + m * 0.4f, r.y, r.w - m * 0.8f, r.h), name, 1, r.h * 0.50f, 0, cur ? WHITE : DIM);
            if (cur) nk_fill_rect(c, nk_rect(r.x + r.w * 0.2f, r.y + r.h - H * 0.005f, r.w * 0.6f, H * 0.005f), 0, WHITE);
            if (cur && sel < 0) nk_stroke_rect(c, r, rnd, H * 0.004f, GOLD);
            if (hov && click && !cur) { q->pick(t); moved = true; }
        }
        nu_nn = 0; if (q->notes && !moved) q->notes(nu_line);      /* the page's own notes, under its rows */
        const float nh = H * 0.032f, top = head + m * 1.6f, bot = H - helph - m; float area = bot - top - (nu_nn ? nh * (float)nu_nn + m * 1.2f : 0);
        /* the rows: one column while they fit, then two, on a wide screen three; more go on another sheet */
        const float least = H * 0.056f; int per = (int)(area / least); if (per < 1) per = 1; int cols = n > per || n > 9 ? 2 : 1; if (n > per * 2 && wide > H * 1.6f) cols = 3; if (n > per * cols) { area -= nh; per = (int)(area / least); if (per < 1) per = 1; }
        int use = (n + cols - 1) / cols; if (use > per) use = per; if (use < 1) use = 1; const int cap = use * cols, sheet = sel > 0 ? sel / cap : 0; float rh = area / (float)use; if (rh > H * 0.085f) rh = H * 0.085f;
        const float cw = cols == 1 ? (wide < H * 1.15f ? wide : H * 1.15f) : wide / (float)cols, cx = cols == 1 ? X + (wide - cw) / 2 : X;
        for (int k = 0; k < cap && sheet * cap + k < n && !moved; k++) {
            const int i = sheet * cap + k; if (!nu_get(q, i, l, sizeof l, v, sizeof v, &val, &on, &bar)) continue; const bool s = i == sel;
            const struct nk_rect r = nk_rect(cx + cw * (float)(k / use) + m, top + rh * (float)(k % use), cw - 2 * m, rh - H * 0.010f); const bool hov = nk_input_is_mouse_hovering_rect(in, r), two = v[0] || val;
            const float fh = r.h * 0.56f, a = val ? r.h * 0.8f : r.h * 0.2f, sp = r.w * 0.47f; const struct nk_rect la = nk_rect(r.x + sp, r.y, a, r.h), ra = nk_rect(r.x + r.w - a, r.y, a, r.h), mid = nk_rect(la.x + a, r.y, ra.x - la.x - a, r.h);
            { char *b = strstr(v, " ("); const struct nk_user_font *f = &nu_size[0][1]->handle; if (b && b > v && f->width(f->userdata, fh, v, (int)strlen(v)) > mid.w * 1.15f) *b = 0; }      /* too long: without what is in brackets (the line below says it) */
            { char *b = strstr(l, " ("); const size_t k0 = strlen(l); const struct nk_user_font *f = &nu_size[1][1]->handle; if (two && b && b > l && l[k0 - 1] == ')' && f->width(f->userdata, fh, l, (int)k0) > (sp - r.h * 0.4f) * 1.15f) *b = 0; }      /* the name, likewise */
            nk_fill_rect(c, r, rnd, s ? BLUE : hov ? HOVER : CARD);
            if (s) { nk_stroke_rect(c, r, rnd, H * 0.0035f, WHITE); nk_fill_rect(c, nk_rect(r.x + H * 0.004f, r.y + r.h * 0.2f, H * 0.007f, r.h * 0.6f), 0, GOLD); }
            nu_put(c, nk_rect(r.x + r.h * 0.35f, r.y, two ? sp - r.h * 0.4f : r.w - r.h * 0.7f, r.h), l, 1, fh, -1, on ? WHITE : OFF);
            if (bar >= 0) { const float by = r.y + r.h * 0.80f, bh = r.h * 0.09f; nk_fill_rect(c, nk_rect(mid.x, by, mid.w, bh), bh / 2, nk_rgba(0, 0, 0, 120)); nk_fill_rect(c, nk_rect(mid.x, by, mid.w * (bar > 1 ? 1 : bar), bh), bh / 2, s ? WHITE : GOLD); }
            if (two) nu_put(c, nk_rect(mid.x, r.y - (bar >= 0 ? r.h * 0.08f : 0), mid.w, r.h), v, 0, fh, 0, s ? WHITE : on ? GOLD : OFF);
            if (val) { nu_put(c, la, "<", 1, fh, 0, s ? GOLD : DIM); nu_put(c, ra, ">", 1, fh, 0, s ? GOLD : DIM); }
            if (hov && click) {
                const int d = val && nk_input_is_mouse_hovering_rect(in, la) ? -1 : val && nk_input_is_mouse_hovering_rect(in, ra) ? 1 : 0; q->choose(i); moved = true;
                if (on) { if (!d && q->bar && q->bar(i, -1) >= 0) { if (nk_input_is_mouse_hovering_rect(in, mid)) q->bar(i, (in->mouse.pos.x - mid.x) / mid.w); } else q->press(i, d); }
            }
        }
        float y = bot - nh * (float)nu_nn;
        if (n > cap) { snprintf(l, sizeof l, "Page %d of %d: %s", sheet + 1, (n + cap - 1) / cap, (sheet + 1) * cap < n ? "keep pressing Down for more" : "Up goes back"); nu_put(c, nk_rect(X, y - nh - (nu_nn ? m : 0), wide, nh), l, 0, nh * 0.85f, 0, WHITE); }
        if (nu_nn) nk_fill_rect(c, nk_rect(X + m, y - m * 0.4f, wide - 2 * m, nh * (float)nu_nn + m * 0.6f), rnd, nk_rgba(16, 20, 30, 225));
        for (int i = 0; i < nu_nn; i++, y += nh) nu_put(c, nk_rect(X + m * 2, y, wide - 4 * m, nh), nu_note[i], 0, nh * 0.85f, 0, nk_rgb(205, 211, 226));
        /* what the chosen row does, and the keys */
        const struct nk_rect hr = nk_rect(X + m, H - helph, wide - 2 * m, helph - m); nk_fill_rect(c, hr, rnd, BASE); char what[200] = "", more[420] = ""; const int now = q->sel(); name = ""; cur = false;
        for (int t = 0; !cur && q->tab(t, &name, &cur); t++) { }
        if (q->taking) { snprintf(what, sizeof what, "%s", q->taking); snprintf(more, sizeof more, "Esc cancels."); }
        else if (now < 0) { snprintf(what, sizeof what, "%s", name); snprintf(more, sizeof more, "Left and Right change the page, Down goes into it."); }
        else if (now < q->rows() && nu_get(q, now, l, sizeof l, v, sizeof v, &val, &on, &bar)) {
            if (q->help) q->help(what, sizeof what, more, sizeof more);
            if (!*what) snprintf(what, sizeof what, "%s", l);
            if (!*more) snprintf(more, sizeof more, "%s", nu_help(l));
            if (!*more) snprintf(more, sizeof more, "%s", !strcmp(name, "Controls") ? (val ? "Enter, then press the key or button for it. Left clears it, Right puts it back as delivered." : "Enter, then press the key or button you want for it.") : val ? "Left and Right change it." : "Enter: choose.");
            const char *b = strstr(v, " ("); if (b && b > v && strlen(v) > 16 && val) { const size_t k = strlen(more); snprintf(more + k, sizeof more - k, "  Now: %s.", v); }
        }
        nu_put(c, nk_rect(hr.x + m, hr.y + hr.h * 0.04f, hr.w - 2 * m, hr.h * 0.34f), what, 1, hr.h * 0.30f, 0, GOLD); nu_put(c, nk_rect(hr.x + m, hr.y + hr.h * 0.37f, hr.w - 2 * m, hr.h * 0.32f), more, 0, hr.h * 0.28f, 0, WHITE);
        nu_put(c, nk_rect(hr.x + hr.w * 0.8f, hr.y + hr.h * 0.04f, hr.w * 0.2f - m, hr.h * 0.24f), "Version " POLYGONIZER_VERSION_STR, 0, hr.h * 0.20f, 1, DIM);
        nu_put(c, nk_rect(hr.x + m, hr.y + hr.h * 0.70f, hr.w - 2 * m, hr.h * 0.26f), "Up / Down  move     Left / Right  change     Enter  choose     Tab  next page     Esc  back to the game", 0, hr.h * 0.23f, 0, DIM);
    }
    nk_end(ctx); ctx->style.window.fixed_background = keep; ctx->style.window.padding = pad0;
}
#endif
