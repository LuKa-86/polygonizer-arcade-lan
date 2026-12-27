#ifndef S23_ACH_H
#define S23_ACH_H
/* s23_ach.h -- RECOMP ACHIEVEMENTS (RecompLauncher) of a System 23 / Gorgon game: each game's table file defines s23_ach -- its id in recomplauncher.json and
 * a function that reads the game's RAM once a frame and fires its events (src/s23_ach.c calls it). Apart from s23_game.h on purpose: the translated
 * program includes that one, and all of it would compile again. */
#include "../../engine/eng_achieve.h"
#include "../../engine/eng_practice.h"
typedef struct { const char *id; void (*frame)(void); } s23_ach_t;
extern const s23_ach_t s23_ach;
extern uint8_t s23_ram[0x1000000];
static inline uint32_t s23_a8(uint32_t a) { return s23_ram[a & 0xFFFFFF]; }          /* main RAM, big-endian; 0x80000000 / 0xA0000000 addresses as they are */
static inline uint32_t s23_a16(uint32_t a) { return s23_a8(a) << 8 | s23_a8(a + 1); }
static inline uint32_t s23_a32(uint32_t a) { return s23_a16(a) << 16 | s23_a16(a + 2); }
static inline float s23_af(uint32_t a) { union { uint32_t u; float f; } x; x.u = s23_a32(a); return x.f; }
static inline uint32_t s23_rd16(uint32_t a, int size) { (void)size; return s23_a16(a); }
static inline void s23_wr16(uint32_t a, int size, uint32_t v) { (void)size; s23_ram[a & 0xFFFFFF] = (uint8_t)(v >> 8); s23_ram[(a + 1) & 0xFFFFFF] = (uint8_t)v; }
static inline void s23_hold(int slot, uint32_t at, int step) { eng_hold(slot, at, 2, step, s23_rd16, s23_wr16); }   /* PRACTICE: this 16-bit clock stands still */
#endif
