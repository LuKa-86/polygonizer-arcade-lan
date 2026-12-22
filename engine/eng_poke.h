#ifndef ENG_POKE_H
#define ENG_POKE_H
/* RR_POKE=from[-to]:addr:size:value,... : a test switch, each value (hex) written into the game's memory at every frame in [from, to] */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
static inline void eng_poke_frame(uint32_t frame, void (*write)(uint32_t, int, uint32_t))
{
    static int np = -1; static uint32_t pf[16], pt[16], pa[16], pv[16]; static int ps[16];
    if (np < 0) { np = 0; const char *e = getenv("RR_POKE");
        while (e && *e && np < 16) { char *q; pf[np] = (uint32_t)strtoul(e, &q, 0); pt[np] = *q == '-' ? (uint32_t)strtoul(q + 1, &q, 0) : 0xFFFFFFFFu;
            unsigned a, v; int s, n = 0; if (sscanf(q, ":%x:%d:%x%n", &a, &s, &v, &n) != 3 || !n) break;
            pa[np] = a; ps[np] = s; pv[np] = v; np++; e = q + n; if (*e == ',') e++; else break; } }
    for (int i = 0; i < np; i++) if (frame >= pf[i] && frame <= pt[i]) write(pa[i], ps[i], pv[i]);
}
#endif
