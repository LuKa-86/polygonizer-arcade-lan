/* eng_ghost.c -- the ghost car (eng_ghost.h). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "eng_ghost.h"
#define MAXF 36000                                     /* ten minutes a race */
#define MAGIC 0x31484750u                              /* "PGH1" */
#define TURN (3.14159265358979 / 32768)
int g_cfg_ghost;
typedef struct { uint32_t magic, frames, laps, course; } head_t;
static eng_ghost_pose mine[MAXF], best[MAXF];
static head_t bh; static uint32_t n; static bool was, spoilt; static int course_now;
static struct { bool on; uint32_t f; int32_t cam[3]; int16_t yaw; } hist[2];    /* this frame and the one before: the list shows the camera one frame late */
static const eng_ghost_car *g_car;
static int lead = -1;                                  /* ENG_GHOST_TEST=n (tests): any race is kept, finished or not, and the ghost drives n frames ahead */

static void file_name(char *p, size_t z, int course, const char *ext) { snprintf(p, z, "ghost_%d.%s", course, ext); }
static void ghost_load(int course)
{
    char p[64]; file_name(p, sizeof p, course, "bin"); memset(&bh, 0, sizeof bh);
    FILE *f = fopen(p, "rb"); if (!f) return;
    head_t h;
    if (fread(&h, sizeof h, 1, f) == 1 && h.magic == MAGIC && h.frames > 0 && h.frames <= MAXF && h.course == (uint32_t)course && fread(best, sizeof best[0], h.frames, f) == h.frames) bh = h;
    fclose(f);
}
static void ghost_save(int course, int laps)
{
    ghost_load(course);               /* (the file may be newer than a loaded save state) */
    if (bh.frames && bh.laps == (uint32_t)laps && bh.frames <= n && lead < 0) return;
    const head_t h = { MAGIC, n, (uint32_t)laps, (uint32_t)course }; char p[64], t[64]; file_name(p, sizeof p, course, "bin"); file_name(t, sizeof t, course, "tmp");
    FILE *f = fopen(t, "wb"); if (!f) return;
    const bool ok = fwrite(&h, sizeof h, 1, f) == 1 && fwrite(mine, sizeof mine[0], n, f) == n;
    if (fclose(f) != 0 || !ok) { remove(t); return; }
    remove(p); if (rename(t, p) == 0) fprintf(stderr, "[GHOST] course %d: %u frames, %d laps kept\n", course, n, laps);
}
void eng_ghost_loaded(void) { spoilt = true; was = false; hist[0].on = hist[1].on = false; }
void eng_ghost_frame(const eng_ghost_car *car, bool racing, bool finished, int course, int laps, eng_ghost_pose at, const int32_t cam[3])
{
    static int env = -1; if (env < 0) { const char *e = getenv("ENG_GHOST"); env = e ? 1 : 0; if (e) g_cfg_ghost = atoi(e); e = getenv("ENG_GHOST_TEST"); if (e) lead = atoi(e); }     /* ENG_GHOST=0|1 (tests; headless reads no cfg) */
    g_car = car;
    if (!racing) spoilt = false; else if (spoilt) return;
    if (racing && !was) { n = 0; course_now = course; ghost_load(course); }
    if (racing) { if (n < MAXF) mine[n] = at; n++; }
    if ((finished || (lead >= 0 && !racing)) && was && n <= MAXF && course == course_now) ghost_save(course, laps);
    was = racing;
    hist[1] = hist[0]; hist[0].on = racing && bh.frames; hist[0].f = n - 1 + (lead > 0 ? (uint32_t)lead : 0); memcpy(hist[0].cam, cam, sizeof hist[0].cam); hist[0].yaw = (int16_t)at.yaw;
}
static void rot(int32_t out[3][3], double m[3][3], double r[3][3])     /* half size (0x4000 = 1), as the game's own cars */
{
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) out[i][j] = (int32_t)lround((m[i][0] * r[0][j] + m[i][1] * r[1][j] + m[i][2] * r[2][j]) * 16383);
}
int eng_ghost_items(eng_list_item *out, int max, bool plain)
{
    if (!g_cfg_ghost || !g_car || !hist[1].on || hist[1].f >= bh.frames) return 0;
    if (plain && abs(hist[1].yaw) > 400) return -1;         /* the car does not point that way: the dashboard, not the road */
    const uint32_t f = hist[1].f, a = f > 6 ? f - 6 : 0, b = f + 6 < bh.frames ? f + 6 : bh.frames - 1;
    const eng_ghost_pose *g = &best[f];
    const double yaw = g->yaw * TURN, s = sin(yaw), c = cos(yaw);
    const double run = hypot((double)best[b].x - best[a].x, (double)best[b].z - best[a].z), up = (double)best[b].y - best[a].y;
    const double pitch = run > 300 ? atan2(up, run) : 0, sp = sin(pitch), cp = cos(pitch);          /* the road's slope, from its own path */
    double flat[3][3] = { { c, 0, -s }, { 0, 1, 0 }, { s, 0, c } }, body[3][3] = { { c, 0, -s }, { -s * sp, cp, -c * sp }, { s * cp, sp, c * cp } };
    const double dx = (double)g->x - hist[1].cam[0], dy = (double)g->y - g_car->drop - hist[1].cam[1], dz = (double)g->z - hist[1].cam[2];
    if (fabs(dx * c - dz * s) < g_car->wid && fabs(dx * s + dz * c) < g_car->len) return 0;           /* the camera would be inside it */
    if (fabs(dx) > 400000 || fabs(dz) > 400000) return 0;
    static double turned; static uint32_t tf; if (f < tf) turned = 0;                                /* the wheels */
    for (; tf != f; tf = f) if (f) turned = fmod(turned + hypot((double)best[f].x - best[f - 1].x, (double)best[f].z - best[f - 1].z) / g_car->roll, 6.283185307);
    const double ws = sin(turned), wc = cos(turned);
    double one[3][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } }, rear[3][3] = { { 1, 0, 0 }, { 0, wc, ws }, { 0, -ws, wc } }, front[3][3] = { { -1, 0, 0 }, { 0, wc, ws }, { 0, ws, -wc } };
    int k = 0;
    for (; k < g_car->nparts && k < max; k++) {
        const eng_ghost_part *p = &g_car->part[k];
        out[k].code = p->code;
        const double ts = sin(p->tilt / 57.29578), tc = cos(p->tilt / 57.29578); double tilt[3][3] = { { tc, ts, 0 }, { -ts, tc, 0 }, { 0, 0, 1 } };
        rot(out[k].m, p->kind == EG_FRONT ? front : p->kind == EG_REAR ? rear : p->tilt ? tilt : one, p->kind == EG_FLAT ? flat : body);
        out[k].t[0] = (int32_t)lround(dx + p->x * body[0][0] + p->y * body[1][0] + p->z * body[2][0]);
        out[k].t[1] = (int32_t)lround(dy + p->x * body[0][1] + p->y * body[1][1] + p->z * body[2][1]);
        out[k].t[2] = (int32_t)lround(dz + p->x * body[0][2] + p->y * body[1][2] + p->z * body[2][2]);
    }
    return k;
}
