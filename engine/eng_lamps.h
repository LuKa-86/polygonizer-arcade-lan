/* eng_lamps.h -- the cabinet's lamps as the game drives them this frame, 0..1 each, for Screen > Cabinet lights (eng_frame.h). Set by the engine or the game, once a frame. */
#ifndef ENG_LAMPS_H
#define ENG_LAMPS_H
enum { ENG_LAMP_START, ENG_LAMP_TOP, ENG_LAMP_HIT, ENG_LAMPS };      /* the start button(s); the lights above the screen (leader lamp, flash); a hit */
#ifdef _WIN32
__declspec(selectany) float g_eng_lamps[ENG_LAMPS];
#else
__attribute__((weak)) float g_eng_lamps[ENG_LAMPS];
#endif
/* THE LEADER LAMP of a racing game: lit while this player is first. From the games' achievement hooks, which know the position. */
static inline void eng_leader(int racing, int position) { g_eng_lamps[ENG_LAMP_TOP] = racing && position == 1 ? 1.0f : 0.0f; }
#endif
