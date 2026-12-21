/* f2_graph.c -- FINAL FURLONG 2's RIDING GRAPH (ours; off by default: key G, or Esc > Riding): the last 8 seconds of the player's speed
 * against the pack's, and the stamina left -- the game's own numbers, read out of its memory, nothing written.
 * The riders' records: 0x8024AE90 + 0x980 n (measured, five races ridden at different paces): +0x22C speed x 256, +0x874 stamina
 * (26341 at the gate, below 0 = spent). 0x8016720E the player's rider, 0x8016737C how many run, 0x8016720A = 36 while a race is ridden. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <SDL2/SDL.h>
#include "s23_game.h"
#include "s23_host.h"
#include "eng_cfg.h"
#include "eng_ui.h"
#include "eng_nk.h"
bool s23_pic_rect_win(float *x, float *y, float *w, float *h);   /* src/s23_window.c: the picture in the window */
const struct nk_user_font *eng_ui_font_big(float px);
extern uint8_t s23_ram[];
#define N 160                                   /* a sample every 3 frames */
static float you[N], pack[N]; static int head, count, live; static float stamina, stamina0;
static int on = -1;
static int rd(uint32_t a) { const uint8_t *p = s23_ram + (a & 0xFFFFFF); return (int)((uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]); }
static int rdh(uint32_t a) { const uint8_t *p = s23_ram + (a & 0xFFFFFF); return p[0] << 8 | p[1]; }
int f2_graph_on(void) { if (on < 0) { const char *e = getenv("F2_TGRAPH"); on = (e ? atoi(e) : eng_cfg_int("riding_graph", 0)) != 0; } return on; }
void f2_graph_set(int v) { on = v; eng_cfg_set_int("riding_graph", v); }
void f2_graph_sample(void)                      /* each vertical blank */
{
    { const char *e = getenv("F2_TGRAPH"); if (e && *e == '2') { live = 1; stamina0 = 100; stamina = 60; count = N; head = 0; for (int i = 0; i < N; i++) { you[i] = 450 + (float)(i % 40); pack[i] = 455; } return; } }      /* TEST: made-up speeds, outside a race */
    const int me = rdh(0x8016720E), n = rdh(0x8016737C);
    if (rdh(0x8016720A) != 36 || n < 2 || n > 16 || me >= n) { live = count = head = 0; stamina0 = 0; return; }
    #define REC(i) (0x8024AE90u + 0x980u * (uint32_t)(i))
    const float v = (float)rd(REC(me) + 0x22C) / 256.f; stamina = (float)rd(REC(me) + 0x874);
    if (stamina > stamina0) stamina0 = stamina;
    live = v > 0.f;
    if (!live || rr_frame % 3) return;
    float s = 0; for (int i = 0; i < n; i++) if (i != me) s += (float)rd(REC(i) + 0x22C) / 256.f;
    you[head] = v; pack[head] = s / (float)(n - 1); head = (head + 1) % N; if (count < N) count++;
}
static void draw(struct nk_context *ctx, int ww, int wh, bool menu_open)
{
    (void)ww; (void)wh; float px, py, pw, ph;
    if (menu_open || !f2_graph_on() || !live || count < 2 || !s23_pic_rect_win(&px, &py, &pw, &ph)) return;
    const float u = ph / 480.f, w = 150 * u, h = 100 * u, x = px + 8 * u, y = py + 341 * u;   /* under the race gauge, clear of the game's messages */
    const struct nk_user_font *f = eng_ui_font_big(11 * u); if (!f) return;
    const struct nk_style_item keep = ctx->style.window.fixed_background; const struct nk_vec2 pad = ctx->style.window.padding;
    ctx->style.window.fixed_background = nk_style_item_color(nk_rgba(0, 0, 0, 170)); ctx->style.window.padding = nk_vec2(0, 0);
    if (nk_begin(ctx, "riding graph", nk_rect(x, y, w, h), NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_NO_INPUT)) {
        struct nk_command_buffer *c = nk_window_get_canvas(ctx);
        const float gx = x + 5 * u, gw = w - 10 * u, gy = y + 17 * u, gh = 62 * u, lo = 400, hi = 500;   /* the speeds of a race */
        const float now = you[(head + N - 1) % N], grp = pack[(head + N - 1) % N], d = now - grp;
        const struct nk_color col = d > 12 ? nk_rgb(255, 90, 60) : d < -8 ? nk_rgb(90, 170, 255) : nk_rgb(90, 230, 90);   /* pulling away hard / dropping back / with them */
        #define Y(v) (gy + gh * (1.f - ((v) < lo ? 0.f : (v) > hi ? 1.f : ((v) - lo) / (hi - lo))))
        for (int k = 1; k < count; k++) {
            const int a = (head + N - count + k - 1) % N, b = (head + N - count + k) % N;
            const float x0 = gx + gw * (float)(N - count + k - 1) / (N - 1), x1 = gx + gw * (float)(N - count + k) / (N - 1);
            nk_stroke_line(c, x0, Y(pack[a]), x1, Y(pack[b]), 1.5f * u, nk_rgb(200, 200, 200));
            nk_stroke_line(c, x0, Y(you[a]), x1, Y(you[b]), 2.5f * u, col);
        }
        char t[48]; snprintf(t, sizeof t, "SPEED %d", (int)(now + .5f));
        nk_draw_text(c, nk_rect(gx, y + 2 * u, gw, 13 * u), t, (int)SDL_strlen(t), f, nk_rgba(0, 0, 0, 0), col);
        snprintf(t, sizeof t, "PACK %d", (int)(grp + .5f)); const float tw = f->width(f->userdata, f->height, t, (int)SDL_strlen(t));
        nk_draw_text(c, nk_rect(gx + gw - tw, y + 2 * u, tw + 2, 13 * u), t, (int)SDL_strlen(t), f, nk_rgba(0, 0, 0, 0), nk_rgb(200, 200, 200));
        const float q = stamina0 > 0 ? stamina / stamina0 : 0, r = q < 0 ? 0 : q > 1 ? 1 : q;
        nk_draw_text(c, nk_rect(gx, y + h - 17 * u, 60 * u, 13 * u), "STAMINA", 7, f, nk_rgba(0, 0, 0, 0), nk_rgb(255, 220, 90));
        const float bx = gx + 56 * u, bw = gw - 56 * u;
        nk_fill_rect(c, nk_rect(bx, y + h - 13 * u, bw, 7 * u), 0, nk_rgb(60, 60, 60));
        nk_fill_rect(c, nk_rect(bx, y + h - 13 * u, bw * r, 7 * u), 0, r < .2f ? nk_rgb(255, 90, 60) : nk_rgb(255, 200, 40));
    }
    nk_end(ctx);
    ctx->style.window.fixed_background = keep; ctx->style.window.padding = pad;
}
static const eng_ui_layer layer = { draw, NULL, NULL };
void f2_graph_init(void) { eng_ui_add_layer(&layer); }
