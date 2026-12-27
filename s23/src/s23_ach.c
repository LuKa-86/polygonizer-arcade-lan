/* s23_ach.c -- RECOMP ACHIEVEMENTS for every System 23 / Gorgon game: s23_ach.frame once a frame (engine/eng_ach_host.h). In the host's tail,
 * outside the saved state: the connection to the launcher belongs to the running program. */
#include <string.h>
#include "s23_ach.h"
#include "../../engine/eng_ach_host.h"
void s23_ach_frame(void)
{
    static int open;
    if (!open) { open = 1;
        const char *n = getenv("S23_INSTANCE"), *c = getenv("S23_CABINET_DIR");   /* several copies on one PC: the first one reports */
        eng_ach_open(s23_ach.id, !getenv("S23_REPLAY") && !(n && atoi(n) > 1) && !(c && *c && c[strlen(c) - 1] > '1' && c[strlen(c) - 1] <= '9'));
        atexit(eng_ach_close); }
    eng_ach_frame(s23_ach.frame);
}
void s23_ach_loaded(void) { eng_ach_loaded(); }
