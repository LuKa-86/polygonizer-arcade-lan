/* eng_frame.h -- round the picture and over it, in every game (three more rows of the Screen page; part of eng_crt.h, drawn right after the picture):
 *   Side artwork    what fills the bars beside a picture narrower than the screen: nothing (as always), a quiet pattern in the game's own colour, or the player's
 *                   own PNG, stretched over the whole window with a see-through middle: bezel.png beside the game, or bezels/<Game's folder>.png or
 *                   bezels/all.png beside the launcher.
 *   Cabinet lights  the cabinet's lamps as light on the picture: the engine sets g_eng_lamps every frame from what the game sends its lamps.
 *   Photo mode      holds the picture still, with the menu out of the way: move, zoom, tilt, pick a look, save a PNG to the game's photos folder.
 * ponytail: the photo is of the flat picture; a camera that flies through the 3D would need each engine's own view matrices. */
#ifndef ENG_FRAME_H
#define ENG_FRAME_H
#include <math.h>
#include <time.h>
#include <errno.h>
#include "eng_png.h"
#ifdef _WIN32
#include <direct.h>
#define fr_mkdir(p) _mkdir(p)
#define fr_cwd _getcwd
#else
#include <sys/stat.h>
#include <unistd.h>
#define fr_mkdir(p) mkdir(p, 0755)
#define fr_cwd getcwd
#endif
#include "eng_lamps.h"

enum { FR_ART, FR_LIGHTS, FR_PHOTO, FR_ROWS };
static const char *const fr_key[2] = { "side_artwork", "cabinet_lights" };
static const char *const fr_art_name[3] = { "off", "pattern", "own" };
static int fr_val[2], fr_read_done; static bool ph_on, ph_menu;       /* ph_menu: the new menu is there to step aside */
static bool fr_take(const char *k, const char *v)
{
    if (!strcmp(k, fr_key[FR_ART])) { for (int i = 0; i < 3; i++) if (!strncmp(v, fr_art_name[i], strlen(fr_art_name[i]))) fr_val[FR_ART] = i; return true; }
    if (!strcmp(k, fr_key[FR_LIGHTS])) { fr_val[FR_LIGHTS] = !strncmp(v, "on", 2) || *v == '1'; return true; }
    return false;
}
static void fr_read(void) { if (fr_read_done) return; fr_read_done = 1; for (int r = 0; r < 2; r++) { const char *v = CRT_GET(fr_key[r]); if (v && *v) fr_take(fr_key[r], v); } }

/* ---- side artwork ---- */
static GLuint fr_tex; static int fr_tex_state;        /* 0 not looked for, 1 there, -1 none */
static void fr_folder(char *b, size_t n)              /* the game's folder's own name ("Rave Racer") */
{
    char d[1024] = ""; if (!fr_cwd(d, sizeof d)) d[0] = 0;
    char *s = d; for (char *c = d; *c; c++) if ((*c == '/' || *c == '\\') && c[1]) s = c + 1;
    snprintf(b, n, "%s", s);
}
static void fr_own(void)
{
    if (fr_tex_state) return;
    fr_tex_state = -1; char g[200], p[300]; fr_folder(g, sizeof g);
    for (int i = 0; i < 3; i++) {
        snprintf(p, sizeof p, i == 0 ? "bezel.png" : i == 1 ? "../../bezels/%s.png" : "../../bezels/all.png", g);
        int w, h; const char *why; uint8_t *px = png_load(p, 8192, &w, &h, &why);
        if (!px) { if (strcmp(why, "cannot open the file")) fprintf(stderr, "[SCREEN] %s: %s\n", p, why); continue; }
        glGenTextures(1, &fr_tex); glBindTexture(GL_TEXTURE_2D, fr_tex); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px); free(px); fr_tex_state = 1;
        fprintf(stderr, "[SCREEN] side artwork %s (%d x %d)\n", p, w, h); break;
    }
}
static void fr_hue(float h, float l, float *c) { for (int i = 0; i < 3; i++) { const float t = fabsf(fmodf(h * 6 + (float)(i == 0 ? 0 : i == 1 ? 4 : 2), 6) - 3) - 1; c[i] = l * (0.35f + 0.65f * (t < 0 ? 0 : t > 1 ? 1 : t)); } }
static unsigned fr_rnd(int a, int b) { unsigned x = (unsigned)a * 374761393u + (unsigned)b * 668265263u; x = (x ^ x >> 13) * 1274126177u; return x ^ x >> 16; }
static void fr_pattern(int x, int y, int w, int h, int ww, int wh)
{
    static float hue = -1; if (hue < 0) { char g[200]; fr_folder(g, sizeof g); unsigned k = 2166136261u; for (char *c = g; *c; c++) k = (k ^ (unsigned char)*c) * 16777619u; hue = (float)(k % 360) / 360; }
    const float q = (float)wh / 9; const int nx = (int)((float)ww / q) + 2;       /* one net of triangles over the window, seen only in the bars */
    const int bar[4][4] = { { 0, 0, x, wh }, { x + w, 0, ww - x - w, wh }, { x, 0, w, y }, { x, y + h, w, wh - y - h } };
    glDisable(GL_TEXTURE_2D); glEnable(GL_SCISSOR_TEST);
    for (int b = 0; b < 4; b++) {
        if (bar[b][2] <= 0 || bar[b][3] <= 0) continue;
        glScissor(bar[b][0], wh - bar[b][1] - bar[b][3], bar[b][2], bar[b][3]); glBegin(GL_TRIANGLES);
        for (int j = 0; j < 10; j++) for (int i = 0; i < nx; i++) {
#define FRP(i, j) ((float)(i) - 0.5f + (float)(fr_rnd(i, j) % 100) / 180) * q, ((float)(j) - 0.5f + (float)(fr_rnd(j, (i) + 77) % 100) / 180) * q
            for (int t = 0; t < 2; t++) {
                const float edge = fabsf(((float)i * q - (float)ww / 2) / ((float)ww / 2)), l = (0.06f + 0.13f * (float)(fr_rnd(i * 2 + t, j + 31) % 100) / 100) * (1.25f - 0.6f * edge); float c[3]; fr_hue(hue, l, c); glColor3f(c[0], c[1], c[2]);
                glVertex2f(FRP(i + (t ? 1 : 0), j)); glVertex2f(FRP(i + 1, j + (t ? 1 : 0))); glVertex2f(FRP(i, j + 1));
            }
#undef FRP
        }
        glEnd();
    }
    glDisable(GL_SCISSOR_TEST);
    float c[3]; fr_hue(hue, 0.55f, c); glColor3f(c[0], c[1], c[2]); const float e = (float)wh / 540 < 1 ? 1 : (float)wh / 540;      /* a thin line where the picture starts */
    glBegin(GL_QUADS);
    if (x > 0) for (int s = 0; s < 2; s++) { const float a = s ? (float)(x + w) : (float)x - e; glVertex2f(a, 0); glVertex2f(a + e, 0); glVertex2f(a + e, (float)wh); glVertex2f(a, (float)wh); }
    if (y > 0) for (int s = 0; s < 2; s++) { const float a = s ? (float)(y + h) : (float)y - e; glVertex2f((float)x, a); glVertex2f((float)(x + w), a); glVertex2f((float)(x + w), a + e); glVertex2f((float)x, a + e); }
    glEnd();
}

/* ---- cabinet lights ---- */
static void fr_glow(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, const float *c, float a)      /* bright along 0-1, gone at 2-3 */
{
    glColor4f(c[0], c[1], c[2], a); glVertex2f(x0, y0); glVertex2f(x1, y1); glColor4f(c[0], c[1], c[2], 0); glVertex2f(x2, y2); glVertex2f(x3, y3);
}
static void fr_lamps(float x, float y, float w, float h)
{
    static float at[ENG_LAMPS]; bool any = false;
    for (int i = 0; i < ENG_LAMPS; i++) { const float t = g_eng_lamps[i]; at[i] = t > at[i] ? t : at[i] * 0.86f + t * 0.14f; if (at[i] > 0.02f) any = true; }
    if (!any) return;
    static const float amber[3] = { 1, 0.72f, 0.25f }, white[3] = { 1, 0.97f, 0.9f }, red[3] = { 1, 0.15f, 0.1f };
    glDisable(GL_TEXTURE_2D); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glShadeModel(GL_SMOOTH); glBegin(GL_QUADS);
    if (at[ENG_LAMP_START] > 0.02f) { const float a = 0.34f * at[ENG_LAMP_START]; fr_glow(x + w * 0.32f, y + h, x + w * 0.68f, y + h, x + w * 0.60f, y + h * 0.90f, x + w * 0.40f, y + h * 0.90f, amber, a); }      /* the button below the screen */
    if (at[ENG_LAMP_TOP] > 0.02f) { const float a = 0.40f * at[ENG_LAMP_TOP]; fr_glow(x, y, x + w, y, x + w, y + h * 0.13f, x, y + h * 0.13f, white, a); }                                                       /* the lights above it */
    if (at[ENG_LAMP_HIT] > 0.02f) { const float a = 0.45f * at[ENG_LAMP_HIT]; fr_glow(x, y, x, y + h, x + w * 0.14f, y + h, x + w * 0.14f, y, red, a); fr_glow(x + w, y, x + w, y + h, x + w * 0.86f, y + h, x + w * 0.86f, y, red, a); }
    glEnd();
}

/* ---- photo mode ---- */
static const char *const ph_look_name[] = { "As it is", "Black and white", "Sepia", "Vivid", "Faded" };
static uint8_t *ph_px; static int ph_w, ph_h, ph_look; static float ph_x, ph_y, ph_zoom, ph_tilt; static bool ph_take, ph_new, ph_save; static GLuint ph_tex; static char ph_say[120]; static Uint32 ph_say_until;
static SDL_EventFilter ph_old; static void *ph_oldu;
static int SDLCALL ph_event(void *u, SDL_Event *e)    /* while it is on, the keys and the pad are its own: the game and its menu get nothing of them */
{
    (void)u; int k = 0;
    if (e->type == SDL_QUIT || e->type == SDL_WINDOWEVENT) return 1;
    if (e->type == SDL_KEYDOWN) k = e->key.keysym.sym;
    else if (e->type == SDL_MOUSEWHEEL) k = e->wheel.y > 0 ? '+' : '-';
    else if (e->type == SDL_CONTROLLERBUTTONDOWN) switch (e->cbutton.button) {
        case SDL_CONTROLLER_BUTTON_DPAD_UP: k = SDLK_UP; break; case SDL_CONTROLLER_BUTTON_DPAD_DOWN: k = SDLK_DOWN; break; case SDL_CONTROLLER_BUTTON_DPAD_LEFT: k = SDLK_LEFT; break; case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: k = SDLK_RIGHT; break;
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: k = '+'; break; case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: k = '-'; break; case SDL_CONTROLLER_BUTTON_X: k = 'l'; break; case SDL_CONTROLLER_BUTTON_Y: k = 'e'; break;
        case SDL_CONTROLLER_BUTTON_A: k = SDLK_RETURN; break; case SDL_CONTROLLER_BUTTON_B: k = SDLK_ESCAPE; break; }
    const float s = 0.03f / ph_zoom;
    switch (k) {
    case SDLK_UP: ph_y -= s; break; case SDLK_DOWN: ph_y += s; break; case SDLK_LEFT: ph_x -= s; break; case SDLK_RIGHT: ph_x += s; break;
    case '+': case '=': case SDLK_KP_PLUS: case SDLK_PAGEUP: ph_zoom = ph_zoom * 1.08f > 6 ? 6 : ph_zoom * 1.08f; break;
    case '-': case SDLK_KP_MINUS: case SDLK_PAGEDOWN: ph_zoom = ph_zoom / 1.08f < 1 ? 1 : ph_zoom / 1.08f; break;
    case 'q': ph_tilt -= 1; break; case 'e': ph_tilt += 1; if (ph_tilt > 45) ph_tilt = -45; break;
    case 'l': ph_look = (ph_look + 1) % 5; ph_new = true; break;
    case '0': ph_x = ph_y = ph_tilt = 0; ph_zoom = 1; break;
    case SDLK_RETURN: case SDLK_KP_ENTER: case SDLK_SPACE: if (e->type != SDL_KEYDOWN || !e->key.repeat) ph_save = true; break;
    case SDLK_ESCAPE: case SDLK_BACKSPACE: ph_on = false; break;
    }
    const float lim = 0.5f - 0.5f / ph_zoom; ph_x = ph_x > lim ? lim : ph_x < -lim ? -lim : ph_x; ph_y = ph_y > lim ? lim : ph_y < -lim ? -lim : ph_y;
    return 0;
}
static void ph_start(void) { if (!ph_menu || ph_on) return; ph_on = ph_take = true; ph_look = 0; ph_x = ph_y = ph_tilt = 0; ph_zoom = 1; ph_say[0] = 0; if (!SDL_GetEventFilter(&ph_old, &ph_oldu)) ph_old = NULL, ph_oldu = NULL; SDL_SetEventFilter(ph_event, NULL); }
static void ph_upload(void)                           /* the held picture in the chosen look */
{
    uint8_t *o = malloc((size_t)ph_w * (size_t)ph_h * 3); if (!o) return;
    for (size_t i = 0; i < (size_t)ph_w * (size_t)ph_h; i++) {
        float c[3]; for (int k = 0; k < 3; k++) c[k] = ph_px[i * 3 + (size_t)k];
        const float g = 0.3f * c[0] + 0.59f * c[1] + 0.11f * c[2];
        for (int k = 0; k < 3; k++) { float v = c[k]; const float s[3] = { 1.08f, 0.92f, 0.72f }; if (ph_look == 1) v = g; else if (ph_look == 2) v = g * s[k]; else if (ph_look == 3) v = (g + (v - g) * 1.35f - 128) * 1.12f + 132; else if (ph_look == 4) v = 30 + (g + (v - g) * 0.7f) * 0.8f;
                                      o[i * 3 + (size_t)k] = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); }
    }
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, ph_w, ph_h, 0, GL_RGB, GL_UNSIGNED_BYTE, o); free(o);
}
static void ph_draw(int x, int y, int w, int h, int ww, int wh)
{
    if (!ph_tex) glGenTextures(1, &ph_tex);
    glBindTexture(GL_TEXTURE_2D, ph_tex);
    if (ph_take) {
        ph_take = false; free(ph_px); ph_px = malloc((size_t)w * (size_t)h * 3); ph_w = w; ph_h = h; if (!ph_px) { ph_on = false; return; }
        glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadBuffer(GL_BACK); glReadPixels(x, wh - y - h, w, h, GL_RGB, GL_UNSIGNED_BYTE, ph_px); ph_new = true;
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    if (ph_new) { ph_new = false; ph_upload(); }
    glEnable(GL_SCISSOR_TEST); glScissor(x, wh - y - h, w, h); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); glEnable(GL_TEXTURE_2D); glDisable(GL_BLEND); glColor4f(1, 1, 1, 1);
    const float a = ph_tilt * 0.0174533f, ca = cosf(a), sa = sinf(a), asp = (float)w / (float)h, z = ph_zoom * (fabsf(ca) + fabsf(sa) * (asp > 1 ? asp : 1 / asp));   /* (a tilted picture still fills its frame) */
    glBegin(GL_QUADS);
    for (int i = 0; i < 4; i++) { const float u = i == 1 || i == 2 ? 1 : 0, v = i > 1 ? 1 : 0, px = (u - 0.5f - ph_x) * (float)w * z, py = (v - 0.5f - ph_y) * (float)h * z;
        glTexCoord2f(u, 1 - v); glVertex2f((float)x + (float)w / 2 + px * ca - py * sa, (float)y + (float)h / 2 + px * sa + py * ca); }
    glEnd(); glDisable(GL_SCISSOR_TEST);
    if (ph_save) {
        ph_save = false; uint8_t *b = malloc((size_t)w * (size_t)h * 3); char p[80]; const time_t t = time(NULL); strftime(p, sizeof p, "photos/%Y-%m-%d_%H-%M-%S.png", localtime(&t)); fr_mkdir("photos");
        bool ok = b != NULL; if (b) { glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadBuffer(GL_BACK); glReadPixels(x, wh - y - h, w, h, GL_RGB, GL_UNSIGNED_BYTE, b); ok = png_save(p, b + (size_t)(h - 1) * (size_t)w * 3, w, h, -w * 3); free(b); }
        snprintf(ph_say, sizeof ph_say, ok ? "Saved: %s" : "Could not save %s", p); ph_say_until = SDL_GetTicks() + 4000; fprintf(stderr, "[SCREEN] photo %s%s\n", p, ok ? "" : ": not saved");
    }
    if (!ph_on) SDL_SetEventFilter(ph_old, ph_oldu);
}
/* what the menu says while it stands aside */
static inline void ph_line(char *b, size_t n)
{
    if (ph_say[0] && !SDL_TICKS_PASSED(SDL_GetTicks(), ph_say_until)) snprintf(b, n, "%s", ph_say);
    else snprintf(b, n, "Arrows  move     + / -  zoom     Q / E  tilt     L  look: %s     0  start again     Enter  save     Esc  back", ph_look_name[ph_look]);
}

/* ---- the three rows, and the drawing ---- */
static void fr_text(int r, char *l, size_t ln, char *v, size_t vn)
{
    static const char *const art[3] = { "Off", "Pattern", "Your own picture" }; fr_read();
    if (r == FR_ART) { snprintf(l, ln, "Side artwork"); snprintf(v, vn, "%s%s", art[fr_val[r]], fr_val[r] == 2 && fr_tex_state < 0 ? " (none found)" : ""); }
    else if (r == FR_LIGHTS) { snprintf(l, ln, "Cabinet lights"); snprintf(v, vn, "%s", fr_val[r] ? "On" : "Off"); }
    else { snprintf(l, ln, "Photo mode"); snprintf(v, vn, "%s", ph_menu ? "Open" : "Needs the new menu style"); }
}
static void fr_change(int r, int dir)
{
    if (r == FR_PHOTO) { if (!dir) ph_start(); return; }
    const int n = r == FR_ART ? 3 : 2; fr_read(); fr_val[r] = (fr_val[r] + (dir ? dir : 1) + n) % n; CRT_SET(fr_key[r], r == FR_ART ? fr_art_name[fr_val[r]] : fr_val[r] ? "on" : "off");
}
static void fr_draw(int x, int y, int w, int h, int ww, int wh)
{
    fr_read(); const bool bars = x > 0 || y > 0 || x + w < ww || y + h < wh; static long tn = -1; static int tl;
    if (tn < 0) { const char *e = getenv("ENG_PHOTOTEST"); tn = 0; if (e && sscanf(e, "%d@%ld", &tl, &tn) != 2) tn = 0; }      /* ENG_PHOTOTEST=<look>@<n>: TEST, a photo of the n-th picture */
    if (tn > 0 && --tn == 0) { ph_menu = true; ph_start(); ph_zoom = 1.6f; ph_tilt = 8; ph_look = tl % 5; ph_save = true; }
    if (!ph_on && !(fr_val[FR_ART] == 1 && bars) && fr_val[FR_ART] != 2 && !fr_val[FR_LIGHTS]) return;
    GLint prog0 = 0; glGetIntegerv(0x8B8D, &prog0); void (APIENTRY *use)(GLuint) = (void (APIENTRY *)(GLuint))SDL_GL_GetProcAddress("glUseProgram"); if (prog0 && use) use(0);
    glPushAttrib(GL_ALL_ATTRIB_BITS); GLint ps[4]; static const GLenum pn[4] = { GL_UNPACK_ALIGNMENT, GL_UNPACK_ROW_LENGTH, GL_PACK_ALIGNMENT, GL_PACK_ROW_LENGTH }; for (int i = 0; i < 4; i++) glGetIntegerv(pn[i], &ps[i]);
    glMatrixMode(GL_TEXTURE); glPushMatrix(); glLoadIdentity(); glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); glOrtho(0, ww, wh, 0, -1, 1); glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glViewport(0, 0, ww, wh); glDisable(GL_SCISSOR_TEST); glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glDisable(GL_ALPHA_TEST); glDisable(GL_CULL_FACE); glDisable(GL_STENCIL_TEST); glDisable(GL_FOG); glDisable(GL_LIGHTING); glColorMask(1, 1, 1, 1);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE); glPixelStorei(GL_UNPACK_ROW_LENGTH, 0); glPixelStorei(GL_PACK_ROW_LENGTH, 0);
    if (fr_val[FR_LIGHTS] && !ph_on) fr_lamps((float)x, (float)y, (float)w, (float)h);
    if (ph_on) ph_draw(x, y, w, h, ww, wh);
    if (fr_val[FR_ART] == 1 && bars) { glDisable(GL_BLEND); fr_pattern(x, y, w, h, ww, wh); }
    if (fr_val[FR_ART] == 2) { fr_own(); if (fr_tex_state > 0) {
        glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, fr_tex); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glColor4f(1, 1, 1, 1);
        glBegin(GL_QUADS); glTexCoord2f(0, 0); glVertex2f(0, 0); glTexCoord2f(1, 0); glVertex2f((float)ww, 0); glTexCoord2f(1, 1); glVertex2f((float)ww, (float)wh); glTexCoord2f(0, 1); glVertex2f(0, (float)wh); glEnd(); } }
    glMatrixMode(GL_MODELVIEW); glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_TEXTURE); glPopMatrix();
    for (int i = 0; i < 4; i++) glPixelStorei(pn[i], ps[i]); glPopAttrib(); if (prog0 && use) use((GLuint)prog0);
}
#endif
