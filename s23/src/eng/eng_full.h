/*
 * eng_full.h -- FULL SCREEN THAT STAYS WINDOWS' OWN (header only; called by eng_vsync.h, so every game has it).
 *
 * An OpenGL window of EXACTLY the monitor's size is taken off the desktop by the graphics driver and sent to the monitor directly. On
 * Intel graphics that hand-over can go wrong (27 Dec 2026, Iris Xe, two monitors: black screens when a game opens or closes, both
 * copies stopped for 5 s, 0-2 pictures a second reaching either monitor where this gives 55-60, Windows' own desktop "not responding", a crash inside the driver). One row taller than the monitor and the
 * window is never taken: nothing to hand over or give back. The launcher has always done this.
 * SDL still sees its own full screen (F11, Alt+Tab and the menu work as before); it puts the exact size back when the window comes back
 * from Alt+Tab, so this looks again after every frame. Exclusive full screen (the menu's third choice) is left alone.
 * ENG_FULL=exact: the old way (tests).
 */
#ifndef ENG_FULL_H
#define ENG_FULL_H
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#ifdef _WIN32
#include <windows.h>
#include <SDL2/SDL_syswm.h>
static inline void eng_full_keep(SDL_Window *w)
{
    static int exact = -1; if (exact < 0) { const char *e = getenv("ENG_FULL"); exact = e && !strcmp(e, "exact"); }
    if (exact || !w || (SDL_GetWindowFlags(w) & SDL_WINDOW_MINIMIZED) || (SDL_GetWindowFlags(w) & SDL_WINDOW_FULLSCREEN_DESKTOP) == SDL_WINDOW_FULLSCREEN) return;
    SDL_SysWMinfo i; SDL_VERSION(&i.version); if (!SDL_GetWindowWMInfo(w, &i)) return;
    RECT r; MONITORINFO m = { .cbSize = sizeof m };
    if (!GetWindowRect(i.info.win.window, &r) || !GetMonitorInfoA(MonitorFromRect(&r, MONITOR_DEFAULTTONEAREST), &m)) return;
    if (EqualRect(&r, &m.rcMonitor)) SetWindowPos(i.info.win.window, NULL, r.left, r.top, r.right - r.left, r.bottom - r.top + 1, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
}
#else
static inline void eng_full_keep(SDL_Window *w) { (void)w; }
#endif
#endif
