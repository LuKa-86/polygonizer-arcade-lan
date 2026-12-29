/* eng_crt.h -- THE SCREEN THE PICTURE IS SHOWN ON: an arcade picture tube, a projection cabinet, a mirror cabinet (the menu's Screen page).
 *
 * One pass over the finished picture, before the menu is drawn: the picture is copied out of the window and drawn back through a shader.
 * Included once by each menu (engine/eng_ui.c, s23/src/eng/eng_ui.c, raverace/src/rr_ui.c, src/ui_menu.c), which defines first
 *   CRT_GET(key)       a setting's text, or NULL
 *   CRT_SET(key, val)  sets and saves it
 *                      (a menu that keeps its own settings file: CRT_GET is NULL, and its loader hands each line to crt_line)
 *   CRT_GUN            non-zero in a light-gun game: the glass stays flat unless asked for (a curved picture moves the target off the aim)
 * Off (the default) touches nothing, and so does a PC without shaders. The looks are by eye, by KIND of screen; no maker's data is in them.
 * Lines and phosphors are worked out in whole pixels of the window, never through the curve: no moire at any size. */
#ifndef ENG_CRT_H
#define ENG_CRT_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#ifndef GL_GENERATE_MIPMAP
#define GL_GENERATE_MIPMAP 0x8191
#endif

enum { CRT_TYPE, CRT_STRENGTH, CRT_LINES, CRT_MASK, CRT_CURVE, CRT_SOFT, CRT_GLOW, CRT_FRINGE, CRT_CORNERS, CRT_GLASS, CRT_ROWS };
#define CRT_TYPES 10
/* each kind of screen, 0..3 for: lines, phosphors, curve, softness, glow, fringes, corners, glass; then the phosphor pattern (0 slots, 1 dots,
 * 2 stripes), projection (1 rear, 2 front, 3 mirror), black level (1/100) and warmth (1/100) */
static const struct { const char *key, *name; signed char v[8], pat, proj, black, warm; } crt_type[CRT_TYPES] = {
    { "off",       "Off (clean picture)",        { 0, 0, 0, 0, 0, 0, 0, 0 }, 0, 0, 0, 0 },
    { "arcade29",  "29-inch monitor",    { 2, 2, 1, 1, 1, 0, 1, 0 }, 0, 0, 1, 0 },
    { "arcade33",  "33-inch monitor",{ 2, 3, 2, 1, 1, 1, 1, 0 }, 0, 0, 1, 1 },
    { "arcade25",  "25-inch monitor", { 3, 1, 2, 1, 1, 0, 1, 0 }, 1, 0, 1, 0 },
    { "flat",      "Flat monitor",          { 1, 2, 0, 0, 1, 0, 0, 0 }, 2, 0, 0, -1 },
    { "worn",      "Worn monitor",          { 2, 2, 2, 3, 3, 3, 2, 1 }, 0, 0, 4, 4 },
    { "rear",      "50-inch projection",{ 0, 0, 0, 2, 2, 1, 2, 0 }, 0, 1, 3, 1 },
    { "rear_old",  "Worn projection", { 0, 0, 0, 3, 2, 3, 3, 0 }, 0, 1, 6, 3 },
    { "front",     "Big-screen projector",  { 0, 0, 0, 2, 1, 1, 1, 0 }, 0, 2, 5, 1 },
    { "mirror",    "Mirror cabinet",             { 1, 0, 3, 1, 2, 0, 3, 1 }, 0, 3, 1, 0 },
};
static const char *const crt_key[CRT_ROWS] = { "screen_type", "screen_strength", "screen_lines", "screen_phosphors", "screen_curve", "screen_softness", "screen_glow", "screen_fringes", "screen_corners", "screen_glass" };
static const char *const crt_label[CRT_ROWS] = { "Screen type", "Strength", "Scan lines", "Phosphor pattern", "Curved glass", "Softness", "Glow", "Colour fringes", "Dark corners", "Glass reflection" };
static int crt_val[CRT_ROWS] = { 0, 1 };                    /* type; strength 0..2; the others 0 = as the screen type, 1 off .. 4 strong */
static int crt_read_done;
static void crt_take(int r, const char *v)
{
    if (r == CRT_TYPE) { for (int t = 0; t < CRT_TYPES; t++) if (!strncmp(v, crt_type[t].key, strcspn(v, " \r\n")) && strlen(crt_type[t].key) == strcspn(v, " \r\n")) crt_val[r] = t; }
    else { const int n = atoi(v); if (n >= 0 && n <= (r == CRT_STRENGTH ? 2 : 4)) crt_val[r] = n; }
}
static bool fr_take(const char *k, const char *v);
static inline bool crt_line(const char *k, const char *v) { if (fr_take(k, v)) return true; for (int r = 0; r < CRT_ROWS; r++) if (!strcmp(k, crt_key[r])) { crt_take(r, v); return true; } return false; }
static void crt_read(void)
{
    if (crt_read_done) return;
    crt_read_done = 1;
    for (int r = 0; r < CRT_ROWS; r++) {
        const char *v = getenv("ENG_SCREEN");               /* ENG_SCREEN=<type>: TEST, that screen for this run */
        if (r != CRT_TYPE || !v) v = CRT_GET(crt_key[r]);
        if (v && *v) crt_take(r, v);
    }
}
#include "eng_frame.h"                                 /* the rows after these: side artwork, cabinet lights, photo mode */
static int crt_rows(void) { return CRT_ROWS + FR_ROWS; }
static bool crt_on(int r) { crt_read(); if (r == CRT_ROWS + FR_PHOTO) return ph_menu; return r == CRT_TYPE || r >= CRT_ROWS || crt_val[CRT_TYPE] > 0; }
static int crt_level(int r)                                  /* 0..3, what is drawn */
{
    if (crt_val[r]) return crt_val[r] - 1;
    if (r == CRT_CURVE && (CRT_GUN)) return 0;
    return crt_type[crt_val[CRT_TYPE]].v[r - CRT_LINES];
}
static void crt_text(int r, char *l, size_t ln, char *v, size_t vn)
{
    static const char *const lv[4] = { "Off", "Light", "Medium", "Strong" };
    crt_read(); if (r >= CRT_ROWS) { fr_text(r - CRT_ROWS, l, ln, v, vn); return; }
    snprintf(l, ln, "%s", crt_label[r]);
    if (r == CRT_TYPE) snprintf(v, vn, "%s", crt_type[crt_val[r]].name);
    else if (r == CRT_STRENGTH) snprintf(v, vn, "%s", lv[crt_val[r] + 1]);
    else if (crt_val[r]) snprintf(v, vn, "%s", lv[crt_val[r] - 1]);
    else snprintf(v, vn, "As the screen type (%s)", lv[crt_level(r)]);
}
static void crt_change(int r, int dir)
{
    if (!crt_on(r)) return;
    if (r >= CRT_ROWS) { fr_change(r - CRT_ROWS, dir); return; }
    const int n = r == CRT_TYPE ? CRT_TYPES : r == CRT_STRENGTH ? 3 : 5; char b[8];
    crt_val[r] = (crt_val[r] + (dir ? dir : 1) + n) % n;
    snprintf(b, sizeof b, "%d", crt_val[r]);
    CRT_SET(crt_key[r], r == CRT_TYPE ? crt_type[crt_val[r]].key : b);
}

static const char *const CRT_FS =
"uniform sampler2D pic; uniform vec4 size, a, b, d, e;\n"   /* size: w, h, 1/w, 1/h; a: lines, phosphors, curve, softness; b: glow, fringes, corners, glass; d: pattern, projection, black, warmth; e: line height, phosphor size, strength */
"vec3 lin(vec3 c) { return c * c; }\n"
"vec3 at(vec2 p) { return lin(texture2D(pic, p).rgb); }\n"
"vec3 blur(vec2 p, float r) { vec2 o = size.zw * r; return 0.36 * at(p) + 0.12 * (at(p + vec2(o.x, 0.0)) + at(p - vec2(o.x, 0.0)) + at(p + vec2(0.0, o.y)) + at(p - vec2(0.0, o.y)))\n"
"    + 0.04 * (at(p + o) + at(p - o) + at(p + vec2(o.x, -o.y)) + at(p - vec2(o.x, -o.y))); }\n"
"void main() {\n"
"    vec2 st = gl_TexCoord[0].st, px = floor(st * size.xy), c0 = st * 2.0 - 1.0, q = c0; float edge = 1.0;\n"
/* the glass: the picture bulges and its corners are round; the mirror bends the other way */
"    if (a.z > 0.0) { float k = a.z * 0.034; if (d.y > 2.5) q = c0 * (1.0 + 0.5 * k - 0.5 * k * dot(c0, c0)) * (1.0 - 0.25 * k); else { q = c0 * (1.0 + k * c0.yx * c0.yx * vec2(1.0, 1.25));\n"
"        vec2 m = max(abs(q) - 1.0 + 0.05, 0.0) * vec2(size.x * size.w, 1.0); edge = 1.0 - smoothstep(0.05 - 3.0 * size.w, 0.05, length(m)); } }\n"
"    vec2 uv = q * 0.5 + 0.5; float rad = size.y / 480.0;\n"                        /* one of the board's own lines, in pixels */
"    float r = a.w * 0.30 * rad; vec3 c;\n"
"    if (b.y > 0.0) { vec2 o = q * dot(q, q) * b.y * 0.00065 + vec2(b.y * 0.00025, 0.0); vec3 m = at(uv); c = r > 0.0 ? blur(uv, r) : m; c = max(c + vec3(at(uv + o).r - m.r, 0.0, at(uv - o).b - m.b), 0.0); }\n"
"    else c = r > 0.0 ? blur(uv, r) : at(uv);\n"
"    vec3 gl = vec3(0.0); if (b.x > 0.0) { gl = 0.5 * lin(texture2D(pic, uv, 3.0).rgb) + 0.3 * lin(texture2D(pic, uv, 4.5).rgb) + 0.2 * lin(texture2D(pic, uv, 6.0).rgb); }\n"
"    float lum = dot(c, vec3(0.3, 0.6, 0.1));\n"
/* the lines: a bright beam is fatter and closes the gap */
"    if (a.x > 0.0) { float w = 0.5 + 0.5 * cos(6.2831853 * (px.y + 0.5) / e.x), s = a.x * 0.20 * (1.0 - 0.45 * lum); c *= (1.0 - s * w) * (1.0 + 0.5 * s); }\n"
/* the phosphors: slots (staggered), dots, or unbroken stripes; brightened by what they take away */
"    if (a.y > 0.0) { vec2 p = floor(px / e.y); float s = a.y * 0.15, x = p.x;\n"
"        if (d.x > 0.5 && d.x < 1.5) x += 1.5 * floor(mod(p.y, 4.0) / 2.0) + 0.1;\n"
"        float m = mod(floor(x), 3.0); vec3 t = m < 0.5 ? vec3(1.0, 0.0, 0.0) : m < 1.5 ? vec3(0.0, 1.0, 0.0) : vec3(0.0, 0.0, 1.0);\n"
"        float gap = d.x < 0.5 ? step(3.5, mod(p.y + 2.0 * mod(floor(x / 3.0), 2.0), 4.0)) : 0.0;\n"
"        c *= mix(vec3(1.0), t * (1.0 - 0.6 * gap), s) / (1.0 - s * (d.x < 0.5 ? 0.72 : 0.6667)); }\n"
"    c += gl * b.x * 0.11;\n"
/* projection: brightest in the middle, blacks grey, the screen's fine ribs or weave */
"    if (d.y > 0.5 && d.y < 2.5) { float h = dot(c0, c0); c *= 1.10 - (0.11 + 0.05 * e.z) * h; if (d.y < 1.5) c *= 1.0 - 0.05 * step(0.5, mod(px.x, 2.0)); else { vec2 v = mod(px, 3.0); c *= 1.0 - 0.05 * step(1.5, max(v.x, v.y)); } }\n"
"    if (b.z > 0.0) { vec2 v = c0 * c0; c *= 1.0 - b.z * 0.17 * smoothstep(0.35, 1.9, v.x + v.y); }\n"
"    c = c * (1.0 - d.z) + d.z * d.z * 1.2; c *= vec3(1.0 + d.w, 1.0, 1.0 - 1.4 * d.w);\n"
"    if (b.w > 0.0) { float w = st.x * 0.62 + st.y * 0.55; c += b.w * 0.006 * (smoothstep(0.50, 0.60, w) * smoothstep(0.82, 0.66, w) + 0.6 * smoothstep(0.86, 0.89, w) * smoothstep(0.95, 0.91, w)) * (0.35 + 0.65 * st.y); }\n"
"    gl_FragColor = vec4(sqrt(clamp(c * edge, 0.0, 1.0)), 1.0);\n"
"}\n";

static struct { GLuint (APIENTRY *shader)(GLenum); void (APIENTRY *source)(GLuint, GLsizei, const char *const *, const GLint *); void (APIENTRY *compile)(GLuint), (APIENTRY *link)(GLuint), (APIENTRY *use)(GLuint), (APIENTRY *unit)(GLenum);
    void (APIENTRY *shader_iv)(GLuint, GLenum, GLint *), (APIENTRY *prog_iv)(GLuint, GLenum, GLint *), (APIENTRY *shader_log)(GLuint, GLsizei, GLsizei *, char *);
    GLuint (APIENTRY *program)(void); void (APIENTRY *attach)(GLuint, GLuint); GLint (APIENTRY *loc)(GLuint, const char *); void (APIENTRY *u4f)(GLint, GLfloat, GLfloat, GLfloat, GLfloat); } crt_gl;
static int crt_state; static GLuint crt_prog, crt_tex; static GLint crt_u[5]; static int crt_tw, crt_th;
static int crt_start(void)
{
#define L(m, n) if (!(*(void **)&crt_gl.m = SDL_GL_GetProcAddress(n))) return -1
    L(shader, "glCreateShader"); L(source, "glShaderSource"); L(compile, "glCompileShader"); L(link, "glLinkProgram"); L(use, "glUseProgram"); L(shader_iv, "glGetShaderiv"); L(prog_iv, "glGetProgramiv");
    L(shader_log, "glGetShaderInfoLog"); L(program, "glCreateProgram"); L(attach, "glAttachShader"); L(loc, "glGetUniformLocation"); L(u4f, "glUniform4f"); L(unit, "glActiveTexture");
#undef L
    const GLuint s = crt_gl.shader(0x8B30); GLint ok = 0;
    crt_gl.source(s, 1, &CRT_FS, NULL); crt_gl.compile(s); crt_gl.shader_iv(s, 0x8B81, &ok);
    if (!ok) { char m[600] = ""; crt_gl.shader_log(s, sizeof m, NULL, m); fprintf(stderr, "[SCREEN] shader: %s\n", m); return -1; }
    crt_prog = crt_gl.program(); crt_gl.attach(crt_prog, s); crt_gl.link(crt_prog); crt_gl.prog_iv(crt_prog, 0x8B82, &ok);
    if (!ok) return -1;
    static const char *const n[5] = { "size", "a", "b", "d", "e" };
    for (int i = 0; i < 5; i++) crt_u[i] = crt_gl.loc(crt_prog, n[i]);
    return 1;
}
/* the picture at x, y (from the window's top left), w x h, in a window ww x wh: all in real pixels */
static void crt_picture(int x, int y, int w, int h, int ww, int wh)
{
    crt_read();
    const int t = crt_val[CRT_TYPE];
    if (!t || w < 64 || h < 64) return;
    if (!crt_state) { crt_state = crt_start(); fprintf(stderr, "[SCREEN] screen types: %s\n", crt_state > 0 ? "ready" : "not on this PC (no shaders)"); }
    if (crt_state < 0) return;
    static int tm = -1; if (tm < 0) tm = getenv("ENG_SCREENTIME") != NULL;   /* ENG_SCREENTIME=1: TEST, what it costs */
    Uint64 t0 = 0; if (tm) { glFinish(); t0 = SDL_GetPerformanceCounter(); }
    const float k = 0.6f + 0.4f * (float)crt_val[CRT_STRENGTH];
    float v[CRT_ROWS] = { 0 };
    for (int r = CRT_LINES; r < CRT_ROWS; r++) v[r] = (float)crt_level(r) * (r == CRT_CURVE ? 1 : k);
    const bool mips = v[CRT_GLOW] > 0;
    GLint prog0 = 0; glGetIntegerv(0x8B8D, &prog0);
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    crt_gl.unit(0x84C0);
    glMatrixMode(GL_TEXTURE); glPushMatrix(); glLoadIdentity();
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); glOrtho(0, ww, wh, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glViewport(0, 0, ww, wh);
    glDisable(GL_SCISSOR_TEST); glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glDisable(GL_ALPHA_TEST); glDisable(GL_CULL_FACE); glDisable(GL_STENCIL_TEST); glDisable(GL_FOG); glDisable(GL_LIGHTING);
    glColorMask(1, 1, 1, 1); glEnable(GL_TEXTURE_2D);
    if (!crt_tex) glGenTextures(1, &crt_tex);
    glBindTexture(GL_TEXTURE_2D, crt_tex); glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, mips);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mips ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (crt_tw != w || crt_th != h) { glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL); crt_tw = w; crt_th = h; }
    glReadBuffer(GL_BACK); glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, x, wh - y - h, w, h);
    const float line = (float)(h / 480.0 + 0.5), lh = line < 3 ? 3 : (float)(int)line;      /* the board's 480 lines, at least three pixels each to be seen */
    const float dot = (float)((h * (t == 2 ? 5 : 4)) / 4320 > 1 ? (h * (t == 2 ? 5 : 4)) / 4320 : 1);
    crt_gl.use(crt_prog);
    crt_gl.u4f(crt_u[0], (float)w, (float)h, 1.0f / (float)w, 1.0f / (float)h);
    crt_gl.u4f(crt_u[1], v[CRT_LINES], v[CRT_MASK], v[CRT_CURVE], v[CRT_SOFT]);
    crt_gl.u4f(crt_u[2], v[CRT_GLOW], v[CRT_FRINGE], v[CRT_CORNERS], v[CRT_GLASS]);
    crt_gl.u4f(crt_u[3], crt_type[t].pat, crt_type[t].proj, (float)crt_type[t].black * 0.01f * k * 2.0f, (float)crt_type[t].warm * 0.01f * k);
    crt_gl.u4f(crt_u[4], lh, dot, k, 0);
    glColor4f(1, 1, 1, 1);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 1); glVertex2f((float)x, (float)y); glTexCoord2f(1, 1); glVertex2f((float)(x + w), (float)y);
    glTexCoord2f(1, 0); glVertex2f((float)(x + w), (float)(y + h)); glTexCoord2f(0, 0); glVertex2f((float)x, (float)(y + h));
    glEnd();
    crt_gl.use((GLuint)prog0);
    glMatrixMode(GL_MODELVIEW); glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_TEXTURE); glPopMatrix();
    glPopAttrib();
    if (tm) { static double sum, most; static int n; glFinish(); const double ms = (double)(SDL_GetPerformanceCounter() - t0) * 1000 / (double)SDL_GetPerformanceFrequency(); sum += ms; if (ms > most) most = ms;
              if (++n == 120) { fprintf(stderr, "[SCREEN] %d x %d: mean %.2f ms, most %.2f\n", w, h, sum / n, most); n = 0; sum = most = 0; } }
}
static void crt_draw(int x, int y, int w, int h, int ww, int wh)
{
    crt_picture(x, y, w, h, ww, wh); fr_draw(x, y, w, h, ww, wh);
    static long at = -1, n, every; static const char *to;           /* ENG_SCREENSHOT=<n>:<file.ppm>: TEST, the window as it is after the n-th picture (no menu); <n>/<m>:<file%05ld.ppm>: that one and every m-th after it */
    if (at < 0) { const char *e = getenv("ENG_SCREENSHOT"); at = e ? atol(e) : 0; to = e && strchr(e, ':') ? strchr(e, ':') + 1 : NULL; every = to && strchr(e, '/') && strchr(e, '/') < to ? atol(strchr(e, '/') + 1) : 0; }
    if (!to || ++n < at || (n > at && (!every || (n - at) % every))) return;
    char name[1024]; if (every) snprintf(name, sizeof name, to, n); else snprintf(name, sizeof name, "%s", to);
    unsigned char *b = malloc((size_t)ww * (size_t)wh * 3); FILE *f = b ? fopen(name, "wb") : NULL;
    if (f) { glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadBuffer(GL_BACK); glReadPixels(0, 0, ww, wh, GL_RGB, GL_UNSIGNED_BYTE, b); fprintf(f, "P6\n%d %d\n255\n", ww, wh);
             for (int l = wh - 1; l >= 0; l--) { fwrite(b + (size_t)l * (size_t)ww * 3, 3, (size_t)ww, f); }
             fclose(f); }
    free(b);
}
#endif
