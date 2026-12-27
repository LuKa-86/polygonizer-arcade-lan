/* TIME CRISIS 2'S OWN COPY of namco-2x-systems engine/eng_crosshair.c (copied 2026-10-14). TC2 is independent of the System 22 project: change it here. */
/* eng_crosshair.c -- the custom crosshair image (eng_crosshair.h). The PNG reader: eng_png.h. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <dirent.h>
#include <SDL2/SDL.h>
#include "eng_gl.h"
#include "eng_cfg.h"
#include "eng_crosshair.h"
#include "../../../engine/eng_png.h"

#define XH_MAX 256                                  /* the largest image, per side */
#define XH_FILES 64
static char files[XH_FILES][700];                   /* [0] unused: the built-in cross; then the images (paths) */
static char names[XH_FILES][64];
static int nfiles = 1, scanned, cur;                /* cur 0 = built-in */
static GLuint tex; static int tex_w, tex_h, tex_for = -1, failed_for = -1;

static int cmp_name(const void *a, const void *b) { return strcmp((const char *)a, (const char *)b); }
static void add(const char *rel, const char *name)
{
    if (nfiles >= XH_FILES) return;
    snprintf(files[nfiles], sizeof files[0], "%s", rel);
    snprintf(names[nfiles], sizeof names[0], "%s", name);
    nfiles++;
}
static void scan_dir(const char *dir)                /* dir: "" (the working directory) or a folder ending in a separator */
{
    char p[700];
    snprintf(p, sizeof p, "%scrosshair.png", dir);
    for (int i = 1; i < nfiles; i++) if (!strcmp(files[i], p)) return;   /* the same folder twice */
    FILE *f = fopen(p, "rb"); if (f) { fclose(f); add(p, "crosshair.png"); }
    snprintf(p, sizeof p, "%scrosshairs", dir);
    DIR *d = opendir(p);
    if (!d) return;
    char found[XH_FILES][64]; int n = 0;
    for (struct dirent *e; (e = readdir(d)) && n < XH_FILES; ) {
        const size_t l = strlen(e->d_name);
        if (l > 4 && l < 60 && !SDL_strcasecmp(e->d_name + l - 4, ".png")) snprintf(found[n++], 64, "%s", e->d_name);
    }
    closedir(d);
    qsort(found, (size_t)n, sizeof found[0], cmp_name);
    for (int i = 0; i < n; i++) {
        int dup = 0; for (int j = 1; j < nfiles; j++) dup |= !strcmp(names[j], found[i]);
        if (dup) continue;                          /* the same file name in both folders: the first one found */
        char rel[700]; snprintf(rel, sizeof rel, "%scrosshairs/%s", dir, found[i]); add(rel, found[i]);
    }
}
/* the working directory (the game's folder: launch.sh, a double-click on Windows) and the program's own folder */
static void scan(void)
{
    if (scanned) return;
    scanned = 1;
    scan_dir("");
    char *bp = SDL_GetBasePath();
    if (bp) { scan_dir(bp); SDL_free(bp); }
    /* the saved choice is the file NAME, so it survives the folder moving */
    const char *want = eng_cfg_get("crosshair_image");
    cur = 0;
    if (want && *want) for (int i = 1; i < nfiles; i++) if (!strcmp(names[i], want)) cur = i;
}
int eng_xhair_count(void) { scan(); return nfiles - 1; }
const char *eng_xhair_name(void) { scan(); return cur ? names[cur] : "built-in"; }
void eng_xhair_step(int dir)
{
    scan();
    cur = ((cur + (dir < 0 ? -1 : 1)) % nfiles + nfiles) % nfiles;
    eng_cfg_set("crosshair_image", cur ? names[cur] : "");
}

int eng_xhair_draw(float x, float y, float pic_h)
{
    scan();
    if (!cur || cur == failed_for) return 0;
    GLint keep = 0; glGetIntegerv(GL_TEXTURE_BINDING_2D, &keep);   /* the caller's texture is put back */
    if (tex_for != cur) {
        const char *p = files[cur];
        int w, h; const char *why;
        uint8_t *rgba = png_load(p, XH_MAX, &w, &h, &why);
        if (!rgba) { fprintf(stderr, "[HOST] crosshair image %s: %s -- the built-in cross is used\n", p, why); failed_for = cur; glBindTexture(GL_TEXTURE_2D, (GLuint)keep); return 0; }
        if (!tex) glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
        free(rgba);
        tex_w = w; tex_h = h; tex_for = cur;
        fprintf(stderr, "[HOST] crosshair image %s (%d x %d)\n", p, w, h);
    }
    const float k = pic_h / 1080.0f, hw = tex_w * k / 2, hh = tex_h * k / 2;
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, tex);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glColor4f(1, 1, 1, 1);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex2f(x - hw, y - hh);
    glTexCoord2f(1, 0); glVertex2f(x + hw, y - hh);
    glTexCoord2f(1, 1); glVertex2f(x + hw, y + hh);
    glTexCoord2f(0, 1); glVertex2f(x - hw, y + hh);
    glEnd();
    glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, (GLuint)keep);
    return 1;
}
