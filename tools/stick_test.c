/* stick_test.c -- the check for engine/eng_stick.h and twin_stick.c's binding, with SDL's virtual controller (no hardware):
 *   gcc -Iengine tools/stick_test.c engine/twin_stick.c -lSDL2 -lm -o stick_test   (run it in an empty folder: it writes pads.cfg) */
#define SDL_MAIN_HANDLED
#include "../engine/twin_stick.h"
#include "../engine/eng_stick.h"
#undef NDEBUG
#include <assert.h>
static SDL_Joystick *js; static eng_pad_nav_t nav;
static int feed(void)                                    /* the events as a menu takes them: a binding first, else a step */
{
    SDL_Event e; int step = 0;
    SDL_JoystickUpdate(); SDL_GameControllerUpdate();
    while (SDL_PollEvent(&e)) {
        ts_event(&e);
        if (ts_capturing() >= 0) { eng_pad_nav(&nav, &e); eng_pad_nav_wait(&nav); ts_capture_event(&e); continue; }
        const int s = eng_pad_nav(&nav, &e); if (s) step = s;
    }
    return step;
}
static int stick(int x, int y) { SDL_JoystickSetVirtualAxis(js, 0, (Sint16)x); SDL_JoystickSetVirtualAxis(js, 1, (Sint16)y); return feed(); }
int main(void)
{
    static const ts_def d[1] = { { "Stick left", "aim_left", "Left", "-leftx" } }; char v[96], l[64];
    remove("pads.cfg");
    assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER));
    SDL_VirtualJoystickDesc q; SDL_zero(q); q.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION; q.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
    q.naxes = SDL_CONTROLLER_AXIS_MAX; q.nbuttons = SDL_CONTROLLER_BUTTON_MAX; q.vendor_id = 0x045E; q.product_id = 0x028E; q.name = "test";
    const int at = SDL_JoystickAttachVirtualEx(&q); assert(at >= 0); js = SDL_JoystickOpen(at); SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    ts_init(d, 1, NULL); SDL_GameController *gc = eng_pad_nth(0); assert(gc);
    stick(0, 0);
    /* binding: pushed left it is bound, and the same push is no Left (which would clear it); let go, then left again is a Left */
    ts_change(0, 0); assert(!stick(-18000, 0)); assert(!stick(-30000, 0)); assert(ts_capturing() < 0);
    assert(!stick(-32768, 0)); ts_value_text(0, v, sizeof v); assert(strstr(v, "LS left"));
    assert(!stick(0, 0)); assert(stick(-32768, 0) == 3); assert(!stick(-31000, 0)); stick(0, 0);
    /* already held left when the binding starts: its way back, overshoot and all, is not "right" */
    stick(-32768, 0); ts_change(0, 0); stick(-20000, 0); assert(ts_capturing() == 0); stick(0, 0); assert(ts_capturing() == 0);
    stick(-32768, 0); ts_value_text(0, v, sizeof v); assert(strstr(v, "LS left")); stick(0, 0);
    /* a push down that leans left is Down only */
    assert(stick(-21000, 32000) == 2); assert(!stick(-24000, 32000)); stick(0, 0);
    /* centring: a stick that rests off its middle reads 0 there and still reaches both ends; a held stick is refused */
    stick(6000, -5000); assert(eng_pad_axis(gc, 0) == 6000);
    assert(eng_pad_centre()); assert(eng_pad_axis(gc, 0) == 0 && eng_pad_axis(gc, 1) == 0);
    stick(32767, -32768); assert(eng_pad_axis(gc, 0) == 32767 && eng_pad_axis(gc, 1) == -32768); assert(!eng_pad_centre());
    stick(-32768, 32767); assert(eng_pad_axis(gc, 0) == -32768 && eng_pad_axis(gc, 1) == 32767);
    eng_pad_load(true); assert(g_eng_pad.n == 1);                 /* read back from the file */
    stick(6000, -5000); assert(eng_pad_axis(gc, 0) == 0);
    eng_pad_change(1, 1); eng_pad_change(1, 1); stick(8500, -5000); assert(g_eng_pad.dz == 10 && eng_pad_axis(gc, 0) == 0);
    stick(32767, 0); assert(eng_pad_axis(gc, 0) == 32767); eng_pad_text(1, l, sizeof l, v, sizeof v); assert(!strcmp(v, "10%"));
    eng_pad_uncentre(); eng_pad_change(1, -1); eng_pad_change(1, -1); stick(6000, 0); assert(eng_pad_axis(gc, 0) == 6000);
    printf("stick_test: all passed\n"); return 0;
}
