/*
 * rr_view.c -- ONE GAME ON SEVERAL SCREENS (Ridge Racer Full Scale: three projectors, one System 22 board each).
 *
 * The real machine's centre board reads the car and tells the two side boards where to look; the side boards only draw (a DIP switch
 * picks each board's view). Here every copy runs the whole game: fed the same controls on the same frames, they play the same race
 * (checked: the same time and speed in all three views), so only the view differs. The centre copy ("lead") sends its controls each
 * frame over UDP on this PC; a side copy ("follow") waits for that frame's controls and takes them instead of its own.
 * THE SIDE VIEWS: the same game with the camera turned one screen's width (ENG_VIEWYAW=-33 / 33, engine/slave_list.c: the centre's view
 * is 33 degrees wide) and no text layer (RR_NO_TEXT=1: the time and position are on the centre screen only, as the machine's).
 * (Full Scale's own DIP SW3 views turn 46 degrees and draw a quarter of a 2x2 picture: not this machine's three screens side by side.)
 *   RR_VIEWLINK=lead:PORT[,PORT...]   the centre: send each frame's controls to these local ports
 *   RR_VIEWLINK=follow:PORT          a side: take the controls from this port (no EEPROM saving: the centre keeps the records)
 *   RR_SCREEN=L|C|R                  the window in that third of the monitor (windowed) or on that monitor, left to right (full screen)
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#ifdef _WIN32
#include <winsock2.h>
typedef int socklen_t;
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#define closesocket close
#endif
#include "rr_hw.h"

extern uint32_t rr_frame;
typedef struct { uint32_t magic, frame; uint16_t inputs, steer, gas, brake; } pkt;
#define VIEW_MAGIC 0x52465657u                 /* "RFVW" */

static int mode = -1;                          /* 0 off, 1 lead, 2 follow */
static int sock = -1, nports, ports[4];
static pkt ring[256];                          /* follow: received controls by frame (frame & 255) */
static bool have[256];

static void init(void)
{
    mode = 0;
    const char *e = getenv("RR_VIEWLINK");
    if (!e) return;
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2, 2), &w);
#endif
    const bool lead = !strncmp(e, "lead:", 5), follow = !strncmp(e, "follow:", 7);
    if (!lead && !follow) return;
    for (const char *p = e + (lead ? 5 : 7); *p && nports < 4; ) { ports[nports++] = atoi(p); p = strchr(p, ','); if (!p) break; p++; }
    sock = (int)socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0 || !nports) return;
    if (follow) {
        struct sockaddr_in a; memset(&a, 0, sizeof a);
        a.sin_family = AF_INET; a.sin_port = htons((uint16_t)ports[0]); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);   /* this PC only */
        if (bind(sock, (struct sockaddr *)&a, sizeof a) != 0) { fprintf(stderr, "[VIEW] cannot listen on port %d\n", ports[0]); return; }
    }
    mode = lead ? 1 : 2;
    fprintf(stderr, "[VIEW] %s, port%s %s\n", lead ? "centre: sending the controls" : "side: following the centre's controls", nports > 1 ? "s" : "", e + (lead ? 5 : 7));
}

bool rr_view_follower(void) { if (mode < 0) init(); return mode == 2; }

/* called once a frame, after the controls are read (src/rr_host.c) */
void rr_view_sync(void)
{
    if (mode < 0) init();
    if (mode == 1) {
        pkt p = { VIEW_MAGIC, rr_frame, g_hw.inputs, g_hw.steer, g_hw.gas, g_hw.brake };
        for (int i = 0; i < nports; i++) {
            struct sockaddr_in a; memset(&a, 0, sizeof a);
            a.sin_family = AF_INET; a.sin_port = htons((uint16_t)ports[i]); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
            sendto(sock, (const char *)&p, sizeof p, 0, (struct sockaddr *)&a, sizeof a);
        }
    } else if (mode == 2) {
        const uint32_t want = rr_frame;
        const Uint32 t0 = SDL_GetTicks();
        while (!(have[want & 255] && ring[want & 255].frame == want)) {          /* wait for the centre's frame (2 s at most: then our own) */
            fd_set fs; FD_ZERO(&fs); FD_SET((unsigned)sock, &fs);
            struct timeval tv = { 0, 20000 };
            if (select(sock + 1, &fs, NULL, NULL, &tv) > 0) {
                pkt p;
                if (recv(sock, (char *)&p, sizeof p, 0) == (int)sizeof p && p.magic == VIEW_MAGIC) { ring[p.frame & 255] = p; have[p.frame & 255] = true; }
            }
            if (SDL_GetTicks() - t0 > 2000) { static int warned; if (!warned++) fprintf(stderr, "[VIEW] no controls from the centre for frame %u\n", want); return; }
        }
        const pkt *p = &ring[want & 255];
        g_hw.inputs = p->inputs; g_hw.steer = p->steer; g_hw.gas = p->gas; g_hw.brake = p->brake;
        have[want & 255] = false;
    }
}

/* where this copy's window goes (RR_SCREEN): windowed, a third of the monitor; full screen, the matching monitor left to right */
void rr_view_place(SDL_Window *win, bool fullscreen)
{
    const char *s = getenv("RR_SCREEN");
    if (!s || !win) return;
    const int idx = *s == 'L' || *s == 'l' ? 0 : *s == 'R' || *s == 'r' ? 2 : 1;
    if (fullscreen) {
        const int n = SDL_GetNumVideoDisplays();
        if (n < 3) return;                          /* fewer than three monitors: the usual one */
        int order[16], m = n < 16 ? n : 16;
        for (int i = 0; i < m; i++) order[i] = i;
        for (int i = 1; i < m; i++) for (int j = i; j > 0; j--) {
            SDL_Rect a, b; SDL_GetDisplayBounds(order[j - 1], &a); SDL_GetDisplayBounds(order[j], &b);
            if (b.x < a.x) { const int t = order[j]; order[j] = order[j - 1]; order[j - 1] = t; }
        }
        const int d = order[idx == 0 ? 0 : idx == 2 ? m - 1 : m / 2];
        SDL_SetWindowPosition(win, SDL_WINDOWPOS_CENTERED_DISPLAY(d), SDL_WINDOWPOS_CENTERED_DISPLAY(d));
        return;
    }
    /* one monitor: three borderless 4:3 windows of the same size, edge to edge, the row centred (as large as the monitor allows) */
    SDL_Rect r; SDL_GetDisplayUsableBounds(0, &r);
    int w = r.w / 3, h = w * 3 / 4;
    if (h > r.h) { h = r.h; w = h * 4 / 3; }
    SDL_SetWindowBordered(win, SDL_FALSE);
    SDL_SetWindowSize(win, w, h);
    SDL_SetWindowPosition(win, r.x + (r.w - 3 * w) / 2 + idx * w, r.y + (r.h - h) / 2);
}

/* RR_SCREEN: widescreen off and the 4:3 shape for this run (the saved settings are not changed): a wider picture would overlap the
 * neighbouring screens' views and leave bars between them */
void rr_view_settings(void)
{
    if (!getenv("RR_SCREEN")) return;
    extern int g_cfg_wide, g_cfg_aspect;
    g_cfg_wide = 0; g_cfg_aspect = 1;
}
