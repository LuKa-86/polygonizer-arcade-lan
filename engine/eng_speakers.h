/* eng_speakers.h -- THE CABINET'S SPEAKERS (launcher, Picture and sound for all games > Speakers): $POLY_SPEAKERS=5.1 = the board's own four outputs on a 5.1 card,
 * front left / right to the front pair and rear left / right to the rear pair, and what is below about 110 Hz of all four to the subwoofer.
 * Not set = the stereo pair as always. A card without the speakers: SDL folds the six down to what it has. For the audio outputs (one a program). */
#ifndef ENG_SPEAKERS_H
#define ENG_SPEAKERS_H
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
static int spk_ch = 2; static float spk_a, spk_low[2];
static int spk_open(int hz) { const char *e = getenv("POLY_SPEAKERS"); spk_ch = e && !strcmp(e, "5.1") ? 6 : 2; spk_a = 6.2832f * 110.0f / (float)hz; return spk_ch; }
/* frame i of the card's buffer: front left, front right, centre, subwoofer, rear left, rear right (SDL's order) */
static inline void spk_put(int16_t *o, int i, int l, int r, int rl, int rr)
{
    if (spk_ch == 2) { o[2 * i] = (int16_t)l; o[2 * i + 1] = (int16_t)r; return; }
    spk_low[0] += spk_a * ((float)(l + r + rl + rr) * 0.5f - spk_low[0]); spk_low[1] += spk_a * (spk_low[0] - spk_low[1]);
    const float w = spk_low[1]; o += 6 * i;
    o[0] = (int16_t)l; o[1] = (int16_t)r; o[2] = 0; o[3] = (int16_t)(w > 32767 ? 32767 : w < -32768 ? -32768 : w); o[4] = (int16_t)rl; o[5] = (int16_t)rr;
}
#endif
