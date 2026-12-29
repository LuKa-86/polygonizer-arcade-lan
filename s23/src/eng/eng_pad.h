/* TIME CRISIS 2'S OWN COPY of namco-2x-systems engine/eng_pad.h (copied 2026-10-05). TC2 is independent of the System 22 project: change it here. */
/* eng_pad.h -- what a game pad needs that no game's own table has (header only: every game includes it, no build change).
 *
 * THE STEAM DECK HAS NO KEYBOARD. Esc, F2 and 9 are out of reach, so every game gives the pad a way to the menu:
 *   R3 (right-stick click)        opens and closes it (each game's event loop)
 *   Start held for one second     the Deck's Menu button; a TAP is still the game's own Start (eng_pad_start_hold)
 * and the menu carries what the keyboard shortcuts do (Test mode, Service) -- see the Controls page of each game.
 */
#ifndef ENG_PAD_H
#define ENG_PAD_H
#include <SDL2/SDL.h>
#include <stdbool.h>

/* the message at the start of a game (the launcher's "Menu reminder when a game starts" puts POLY_MENU_TIP=off: none) */
#define ENG_PAD_MENU_HINT eng_pad_menu_hint()
static inline const char *eng_pad_menu_hint(void) { const char *e = SDL_getenv("POLY_MENU_TIP"); return e && !SDL_strcmp(e, "off") ? "" : "Menu: click the right stick (R3) or hold Start"; }

/* is this button held on ANY attached game controller? (the ones the game opened) */
static inline bool eng_pad_held(SDL_GameControllerButton b)
{
    for (int j = 0, n = SDL_NumJoysticks(); j < n; j++) {
        if (!SDL_IsGameController(j)) continue;
        SDL_GameController *c = SDL_GameControllerFromInstanceID(SDL_JoystickGetDeviceInstanceID(j));
        if (c && SDL_GameControllerGetButton(c, b)) return true;
    }
    return false;
}

/* call once per frame: true ONCE when Start has been held for `frames` frames in a row; false again until it is released */
static inline bool eng_pad_start_hold(int frames)
{
    static int n; static bool fired;
    if (!eng_pad_held(SDL_CONTROLLER_BUTTON_START)) { n = 0; fired = false; return false; }
    if (fired) return false;
    if (++n >= frames) { fired = true; return true; }
    return false;
}

/* is any game controller attached? (for the on-screen hint) */
static inline bool eng_pad_present(void)      /* (POLY_TEST_PAD=1, tests: as if one were) */
{
    if (SDL_getenv("POLY_TEST_PAD")) return true;
    for (int j = 0, n = SDL_NumJoysticks(); j < n; j++) if (SDL_IsGameController(j)) return true;
    return false;
}
#endif
