/*
 * s23_audio.c -- the C352's output (src/s23_h8.c generates it in step with the emulated time, 88200 Hz, four channels FL FR RL RR): front and
 * rear summed to stereo (MAME's speaker routes 0+2 left, 1+3 right) and queued to SDL in a window; $S23_WAV=path also writes it to a WAV file
 * (headless runs: the way to listen to, or measure, what the sub-CPU's sound program played).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "s23_game.h"

static SDL_AudioDeviceID dev;
static FILE *wav; static uint32_t wav_frames;
#include "../../engine/eng_level.h"
#include "../../engine/eng_speakers.h"
static int volume_set = 100;

static void wav_header(void)
{
    const uint32_t rate = 88200, bytes = wav_frames * 4;
    uint8_t h[44] = { 'R','I','F','F', 0,0,0,0, 'W','A','V','E', 'f','m','t',' ', 16,0,0,0, 1,0, 2,0 };
    #define PUT32(o, v) do { h[o] = (uint8_t)(v); h[o+1] = (uint8_t)((v) >> 8); h[o+2] = (uint8_t)((v) >> 16); h[o+3] = (uint8_t)((v) >> 24); } while (0)
    PUT32(4, 36 + bytes); PUT32(24, rate); PUT32(28, rate * 4); h[32] = 4; h[34] = 16;
    memcpy(h + 36, "data", 4); PUT32(40, bytes);
    fseek(wav, 0, SEEK_SET); fwrite(h, 1, 44, wav); fseek(wav, 0, SEEK_END);
}
static void wav_close(void) { if (wav) { wav_header(); fclose(wav); wav = NULL; } }

/* the game's speech (s23_game_t speech_voices / speech_bank_*) for the C352's voice gain -- once, before the cfg (eng_disp_load) can override */
static void speech_from_table(void)
{
    static int done; if (done) return; done = 1;
    extern uint32_t g_c352_speech_mask; extern unsigned g_c352_speech_bank_lo, g_c352_speech_bank_hi;
    g_c352_speech_mask = s23_game.speech_voices; g_c352_speech_bank_lo = s23_game.speech_bank_lo; g_c352_speech_bank_hi = s23_game.speech_bank_hi;
}
void s23_audio_open(void)
{
    speech_from_table();
    if (dev) return;
    if (getenv("S23_MUTE")) { fprintf(stderr, "[S23] muted ($S23_MUTE: a linked copy on this PC -- cabinet 1 has the sound)\n"); return; }
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) { fprintf(stderr, "[S23] no audio: %s\n", SDL_GetError()); return; }
    SDL_AudioSpec want = { 0 }, have;
    want.freq = 88200; want.format = AUDIO_S16SYS; want.channels = (Uint8)spk_open(88200); want.samples = 1024;
    dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);           /* SDL converts to the card's own rate */
    if (!dev) { fprintf(stderr, "[S23] no audio device: %s\n", SDL_GetError()); return; }
    SDL_PauseAudioDevice(dev, 0);
}
void s23_audio_volume(int percent) { volume_set = (int)(percent * eng_level() + 0.5); }

/* n board samples (four outputs) as adj times as many, by interpolation; out holds n * 1.03 + 2. Returns how many */
static int stretch(const int16_t *in, int n, double adj, int16_t *out)
{
    static double pos; static int16_t prev[4]; int m = 0;
    for (; pos < n; pos += 1.0 / adj, m++) {
        const int i = (int)pos; const double f = pos - i;
        for (int c = 0; c < 4; c++) { const int a = i ? in[4 * (i - 1) + c] : prev[c]; out[4 * m + c] = (int16_t)(a + (in[4 * i + c] - a) * f); }
    }
    pos -= n; memcpy(prev, in + 4 * (n - 1), sizeof prev);
    return m;
}
#define FILL_TARGET 4410                               /* 50 ms */
void s23_audio_push(const int16_t *s4, int n)
{
    static int tried;
    if (!tried) { tried = 1; speech_from_table();
        extern int g_c352_gain_music, g_c352_gain_fx; extern unsigned g_c352_music_mask;           /* headless tests: the Audio page's gains without a window */
        if (getenv("S23_MUSIC_VOL")) g_c352_gain_music = atoi(getenv("S23_MUSIC_VOL"));
        if (getenv("S23_FX_VOL")) g_c352_gain_fx = atoi(getenv("S23_FX_VOL"));
        { extern int g_c352_gain_voice; if (getenv("S23_VOICE_VOL")) g_c352_gain_voice = atoi(getenv("S23_VOICE_VOL")); }
        if (getenv("S23_MUSIC_VOICES")) g_c352_music_mask = (unsigned)strtoul(getenv("S23_MUSIC_VOICES"), NULL, 16);
        const char *p = getenv("S23_WAV"); if (p && (wav = fopen(p, "wb"))) { fseek(wav, 44, SEEK_SET); atexit(wav_close); } }
    if (!dev && !wav) return;
    const int volume = s23_game.snd_gain ? volume_set * s23_game.snd_gain / 100 : volume_set;
    static int16_t st[2 * 272], r4[4 * 272];
    if (n > 256) n = 256;
    if (n <= 0) return;
    const int queued = dev ? (int)(SDL_GetQueuedAudioSize(dev) / (2u * (unsigned)spk_ch)) : 0;
    if (dev && !wav) {                                 /* STEER THE DELAY (as engine/audio_out.c): play up to 0.5% (far off: 2%) slower or faster to keep 50 ms queued.
                                                        * Left alone the queue crept up to the 0.25 s limit below -- the sound further and further behind until a pause */
        const double err = (double)(FILL_TARGET - queued) / FILL_TARGET, lim = err < -1.0 ? 0.02 : 0.005;
        const double adj = err > 0 ? 1.0 + err * 0.025 : 1.0 + (err * lim < -lim ? -lim : err * lim);
        { static int lg = -1; static Uint32 at; if (lg < 0) lg = getenv("S23_AUDLOG") != NULL;   /* tests: the delay, once a second */
          if (lg && SDL_GetTicks() - at >= 1000) { at = SDL_GetTicks(); fprintf(stderr, "[AUD] %d ms queued, speed %.4f\n", queued * 1000 / 88200, 1.0 / adj); } }
        n = stretch(s4, n, adj, r4); s4 = r4;
    }
    for (int i = 0; i < n; i++) {
        int l = (s4[4 * i] + s4[4 * i + 2]) * volume / 100, r = (s4[4 * i + 1] + s4[4 * i + 3]) * volume / 100;
        st[2 * i] = (int16_t)(l > 32767 ? 32767 : l < -32768 ? -32768 : l);
        st[2 * i + 1] = (int16_t)(r > 32767 ? 32767 : r < -32768 ? -32768 : r);
    }
    if (wav) { fwrite(st, 4, (size_t)n, wav); wav_frames += (uint32_t)n; }
    if (dev) {
        if (queued > 88200 / 4) return;     /* more than 0.25 s queued: the emulation runs ahead -- drop */
        if (spk_ch == 6) {                             /* the four outputs on their own speakers, not folded into two */
            static int16_t o6[6 * 272]; const int m = n;
            for (int i = 0; i < m; i++) { int c[4]; for (int k = 0; k < 4; k++) { c[k] = s4[4 * i + k] * volume / 100; c[k] = c[k] > 32767 ? 32767 : c[k] < -32768 ? -32768 : c[k]; } spk_put(o6, i, c[0], c[1], c[2], c[3]); }
            SDL_QueueAudio(dev, o6, (uint32_t)m * 12);
        } else SDL_QueueAudio(dev, st, (uint32_t)n * 4);
    }
}
