/*
 * eng_savebg.h -- the save made every few seconds DURING PLAY (EEPROM / backup RAM), on a thread of its own. Header only.
 *
 *   eng_save_bg(path, data, saved, size, wait)
 *
 * Writes <data> when it differs from <saved> (the caller's copy of what the file holds; updated once the file is really there). A write on the
 * game's own thread stopped the picture for up to 0.6 s when a virus scanner looked at the new file (Race On!'s course screen, 2026-12-28).
 * wait = true: at exit or a restart -- finishes what is running and writes here and now. One save file per program.
 * Answer: 1 a file was completed, -1 it could not be written (tried again at the next call), 0 nothing to say yet.
 *
 * s23/src/eng/ holds byte-identical copies of this and eng_savefile.h: change both.
 */
#ifndef ENG_SAVEBG_H
#define ENG_SAVEBG_H
#include <stdlib.h>
#include <string.h>
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
#include "eng_savefile.h"

/* the running write, in a block of its own: a save state loaded meanwhile must not touch it (the caller keeps this pointer: eng_ss_keep) */
typedef struct { SDL_Thread *t; SDL_atomic_t done; bool ok; char path[1100]; size_t size; unsigned char data[]; } eng_sbg_job;
static eng_sbg_job *eng_sbg;
static int eng_save_bg_run(void *u) { eng_sbg_job *j = u; j->ok = eng_save_file(j->path, j->data, j->size, true); SDL_AtomicSet(&j->done, 1); return 0; }
static inline int eng_save_bg(const char *path, const void *data, void *saved, size_t size, bool wait)
{
    int r = 0;
    if (eng_sbg) {
        if (!wait && !SDL_AtomicGet(&eng_sbg->done)) return 0;
        SDL_WaitThread(eng_sbg->t, NULL);
        if (eng_sbg->ok) memcpy(saved, eng_sbg->data, size);
        r = eng_sbg->ok ? 1 : -1; free(eng_sbg); eng_sbg = NULL;
        if (!wait) return r;
    }
    if (!memcmp(data, saved, size)) return r;
    eng_sbg_job *j = wait ? NULL : calloc(1, sizeof *j + size);
    if (j) {
        memcpy(j->data, data, size); j->size = size; snprintf(j->path, sizeof j->path, "%s", path);
        if ((j->t = SDL_CreateThread(eng_save_bg_run, "save", j))) { eng_sbg = j; return 0; }
        free(j);
    }
    if (!eng_save_file(path, data, size, true)) return -1;   /* at exit, or no thread to be had */
    memcpy(saved, data, size);
    return 1;
}
#endif
