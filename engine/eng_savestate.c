/*
 * eng_savestate.c -- SAVE STATES for the shared engine's games (Super 22 / System 22, engine/ss22_run.c), as System 23 has them
 * (s23/src/s23_savestate.c): File > Save state / Load state, F5 / F4, one slot beside the game.
 *
 * WHAT IS SAVED: the game's own static data -- between eng_ss_begin.c and eng_ss_end.c, which engine.cmake links first and last of the
 * EMULATION objects (the 68K's register file and RAM, the DSPs, the sound MCU and its C352, the board's chips, the scheduler). The PC's
 * side -- the window, OpenGL, sound out, the menu, the settings, the network -- is linked after the end marker and is not saved.
 * WHERE: the start of rr_tick (the scheduler), outside interrupt handlers. The lifted code reaches rr_tick from a POLL at a call, a
 * backward branch, a dbcc or an rts used as a jump; rr_cur_pc is that instruction. A loaded run undoes what the instruction did before
 * its poll and runs it again (engine/lift_cpu.c rr_ss_resume): its poll lands in rr_tick at the same point as the saving run's.
 * POINTERS: a word that held a pointer in the saving run (into memory that run had) keeps the loading run's value.
 * The same build only: a state from another build is refused (its sizes differ).
 *
 * Tests: ENG_SAVESTATE=<file>:<frame> saves at that frame (the run goes on); ENG_LOADSTATE=<file>[:<frame>] loads at frame 2 or that one.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <setjmp.h>
#include "eng_build_id.h"
#ifdef _WIN32
#include <windows.h>
#endif

extern char eng_ss_data_begin[], eng_ss_data_end[], eng_ss_bss_begin[], eng_ss_bss_end[];
static uint32_t ss_frame, ss_pc;                  /* the frame and the running instruction at this save (eng_ss_point) */
static void no_hint(const char *text, int frames) { (void)text; (void)frames; }
void (*eng_ss_hint)(const char *text, int frames) = no_hint;   /* the host's hint line (eng_ui_set_hint / rr_ui_set_hint) */
void (*eng_ss_after_load)(void);                  /* the host: caches built from the old state (the picture's) */
#define eng_ui_set_hint eng_ss_hint

void *eng_ss_jb[5];                               /* __builtin_setjmp / __builtin_longjmp: no unwinding through the lifted code's C frames
                                                   * (Windows' longjmp walks them with RtlVirtualUnwind, which crashed on them now and then) */
int eng_ss_jb_set;

#define MAGIC "E22SAVE4"
static uint8_t *const sec_lo[2] = { (uint8_t *)eng_ss_data_begin, (uint8_t *)eng_ss_bss_begin };
static uint8_t *const sec_hi[2] = { (uint8_t *)eng_ss_data_end, (uint8_t *)eng_ss_bss_end };

/* ---- THIS PROCESS'S OWN values inside the saved range: a load leaves them as they are ---- */
typedef struct { uint8_t *p; size_t n; uint8_t *tmp; } keep_var;
#define MAXKEEP 64
static keep_var keeps[MAXKEEP]; static int nkeep;
void eng_ss_keep(void *p, size_t n)
{
    for (int i = 0; i < nkeep; i++) if (keeps[i].p == p) return;
    if (nkeep >= MAXKEEP) { fprintf(stderr, "[SAVE] eng_ss_keep: more than %d values, raise MAXKEEP\n", MAXKEEP); exit(1); }   /* one left out would come back wrong after a load */
    keeps[nkeep].p = p; keeps[nkeep].n = n; keeps[nkeep].tmp = malloc(n); nkeep++;
}

/* ---- the memory this process has (a word pointing into it was a pointer) ---- */
typedef struct { uint64_t lo, hi; } region;
static region *map_of(int *n)
{
    region *r = NULL; int cap = 0; *n = 0;
#ifdef _WIN32
    uint8_t *a = NULL; MEMORY_BASIC_INFORMATION mb;
    while (VirtualQuery(a, &mb, sizeof mb) == sizeof mb) {
        if (mb.State == MEM_COMMIT || mb.State == MEM_RESERVE) {
            if (*n == cap) { cap = cap ? cap * 2 : 1024; r = realloc(r, (size_t)cap * sizeof *r); }
            r[*n].lo = (uint64_t)(uintptr_t)mb.BaseAddress; r[*n].hi = r[*n].lo + mb.RegionSize; (*n)++;
        }
        uint8_t *next = (uint8_t *)mb.BaseAddress + mb.RegionSize;
        if (next <= a) break;
        a = next;
    }
#else
    FILE *f = fopen("/proc/self/maps", "r");           /* (Linux; sorted by address) */
    unsigned long long lo, hi; char line[512];
    while (f && fgets(line, sizeof line, f))
        if (sscanf(line, "%llx-%llx", &lo, &hi) == 2) {
            if (*n == cap) { cap = cap ? cap * 2 : 1024; r = realloc(r, (size_t)cap * sizeof *r); }
            r[*n].lo = lo; r[*n].hi = hi; (*n)++;
        }
    if (f) fclose(f);
#endif
    return r;
}
static int in_map(const region *r, int n, uint64_t v)
{
    int lo = 0, hi = n - 1;
    while (lo <= hi) { const int m = (lo + hi) / 2; if (v < r[m].lo) hi = m - 1; else if (v >= r[m].hi) lo = m + 1; else return 1; }
    return 0;
}
/* can a load here keep pointers right? (macOS: no map of this process's memory yet -- no save states there) */
int eng_ss_supported(void)
{
#if defined(_WIN32) || defined(__linux__)
    return 1;
#else
    return 0;
#endif
}

/* the program's own image (Windows: its base and SizeOfImage), for the load's pointer rule */
static void image_range(uint64_t *lo, uint64_t *hi)
{
#ifdef _WIN32
    const uint8_t *b = (const uint8_t *)GetModuleHandleA(NULL);
    const uint32_t pe = *(const uint32_t *)(b + 0x3C);
    *lo = (uint64_t)(uintptr_t)b; *hi = *lo + *(const uint32_t *)(b + pe + 24 + 56);
#else
    *lo = *hi = 0;
#endif
}
static int wr(FILE *f, const void *p, size_t n) { return fwrite(p, 1, n, f) == n; }
static int rd(FILE *f, void *p, size_t n) { return fread(p, 1, n, f) == n; }

static int save(const char *path)
{
    int nr; region *r = map_of(&nr);
    FILE *f = fopen(path, "wb");
    if (!f) { fprintf(stderr, "[SAVE] cannot write %s\n", path); free(r); return 0; }
    uint64_t len[2] = { (uint64_t)(sec_hi[0] - sec_lo[0]), (uint64_t)(sec_hi[1] - sec_lo[1]) };
    uint32_t hdr[4] = { (uint32_t)nr, 0, ss_frame, ss_pc };
    uint64_t base[4] = { (uint64_t)(uintptr_t)sec_lo[0], (uint64_t)(uintptr_t)sec_lo[1], 0, 0 };   /* (a load moves pointers into the state */
    image_range(&base[2], &base[3]);                                                                 /*  and into the program image) */
    const uint64_t id = eng_build_id();
    int ok = wr(f, MAGIC, 8) && wr(f, &id, 8) && wr(f, len, sizeof len) && wr(f, hdr, sizeof hdr) && wr(f, base, sizeof base) && wr(f, r, (size_t)nr * sizeof *r);
    for (int s = 0; s < 2 && ok; s++) ok = wr(f, sec_lo[s], (size_t)len[s]);
    fclose(f); free(r);
    fprintf(stderr, "[SAVE] frame %u at %06X saved to %s (%llu + %llu bytes)%s\n", ss_frame, ss_pc, path,
            (unsigned long long)len[0], (unsigned long long)len[1], ok ? "" : " -- WRITE FAILED");
    if (!ok) remove(path);
    return ok;
}

static int load(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "[LOAD] cannot read %s\n", path); return 0; }
    char m[8]; uint64_t id, len[2], base[4]; uint32_t hdr[4];
    if (!rd(f, m, 8) || memcmp(m, MAGIC, 8) || !rd(f, &id, 8) || !rd(f, len, sizeof len) || !rd(f, hdr, sizeof hdr) || !rd(f, base, sizeof base)) { fprintf(stderr, "[LOAD] %s: not a save state\n", path); fclose(f); return 0; }
    if (id != eng_build_id()) { fprintf(stderr, "[LOAD] %s was saved by another build: not loaded\n", path); fclose(f); return 0; }
    for (int s = 0; s < 2; s++) if (len[s] != (uint64_t)(sec_hi[s] - sec_lo[s])) {
        fprintf(stderr, "[LOAD] %s was saved by another build (its state is %llu bytes, this one's %llu): not loaded\n", path, (unsigned long long)len[s], (unsigned long long)(sec_hi[s] - sec_lo[s]));
        fclose(f); return 0; }
    const int nr = (int)hdr[0];
    region *r = malloc((size_t)(nr ? nr : 1) * sizeof *r);
    int ok = rd(f, r, (size_t)nr * sizeof *r);
    uint8_t *buf[2] = { NULL, NULL };                   /* read whole first: a short file changes nothing */
    for (int s = 0; s < 2 && ok; s++) { buf[s] = malloc((size_t)len[s] ? (size_t)len[s] : 1); ok = buf[s] && rd(f, buf[s], (size_t)len[s]); }
    fclose(f);
    if (!ok) { fprintf(stderr, "[LOAD] %s: cut short, not loaded\n", path); free(buf[0]); free(buf[1]); free(r); return 0; }
    for (int i = 0; i < nkeep; i++) memcpy(keeps[i].tmp, keeps[i].p, keeps[i].n);
    unsigned long kept = 0;
    for (int s = 0; s < 2; s++) {
        uint8_t *base_ = sec_lo[s], *b = buf[s]; size_t i = 0;
        for (; i < (size_t)len[s] && ((uintptr_t)(base_ + i) & 7); i++) base_[i] = b[i];   /* (up to the first aligned word) */
        for (; i + 8 <= (size_t)len[s]; i += 8) {
            uint64_t cur, sav; memcpy(&cur, base_ + i, 8); memcpy(&sav, b + i, 8);
            if (cur == sav) continue;
            int moved = 0;
            for (int t = 0; t < 2 && !moved; t++) if (sav >= base[t] && sav < base[t] + len[t]) {   /* into the state: the same place in this run's */
                const uint64_t v = (uint64_t)(uintptr_t)sec_lo[t] + (sav - base[t]); memcpy(base_ + i, &v, 8); moved = 1; }
            if (!moved && base[3] && sav >= base[2] && sav < base[3]) {   /* into the program image: moved by the images' distance */
                uint64_t lo, hi; image_range(&lo, &hi); const uint64_t v = lo + (sav - base[2]); memcpy(base_ + i, &v, 8); moved = 1; }
            if (moved) continue;
            if (sav >= 0x100000000ull && in_map(r, nr, sav)) { kept++; continue; }   /* the saving run's other pointer: this run's stays */
            memcpy(base_ + i, &sav, 8);
        }
        for (; i < (size_t)len[s]; i++) base_[i] = b[i];
        free(buf[s]);
    }
    for (int i = 0; i < nkeep; i++) memcpy(keeps[i].p, keeps[i].tmp, keeps[i].n);
    free(r);
    fprintf(stderr, "[LOAD] %s: frame %u (%lu pointers kept), carries on at %06X\n", path, hdr[2], kept, hdr[3]);
    return 1;
}

/* ---- requests: the menu / keys, or the test switches ---- */
static char spath[512], lpath[512];
static int sframe = -1, lframe = -1;
void eng_ss_request(const char *path) { snprintf(spath, sizeof spath, "%s", path); sframe = 0; }
void eng_ss_load_request(const char *path) { snprintf(lpath, sizeof lpath, "%s", path); lframe = 0; }

/* A RUNTIME'S SAVE POINT: can = the machine may be saved here, can_load = a load may carry on from here; frame / pc for the file's
 * header and the log. Returns 1 when a state was loaded: the caller carries on from it (the engine's tick point: a longjmp). */
int eng_ss_point(int can, int can_load, uint32_t frame, uint32_t pc)
{
    static int init;
    if (!init) {
        init = 1;
        const char *e = getenv("ENG_SAVESTATE");          /* <file>:<frame> */
        if (e && sframe < 0) { snprintf(spath, sizeof spath, "%s", e); char *c = strrchr(spath, ':'); if (c && c > spath + 1) { *c = 0; sframe = atoi(c + 1); } }
        e = getenv("ENG_LOADSTATE");                      /* <file>[:<frame>] */
        if (e && lframe < 0) { snprintf(lpath, sizeof lpath, "%s", e); lframe = 2; char *c = strrchr(lpath, ':'); if (c && c > lpath + 1) { *c = 0; lframe = atoi(c + 1); } }
    }
    if (!can) return 0;
    ss_frame = frame; ss_pc = pc;
    if (sframe >= 0 && (int)frame >= sframe) {
        sframe = -1;
        eng_ui_set_hint(save(spath) ? "STATE SAVED (F5)   -   F4 LOADS IT" : "THE STATE COULD NOT BE SAVED", 60 * 3);
    }
    if (lframe >= 0 && (int)frame >= lframe && can_load) {
        lframe = -1;
        if (!load(lpath)) { eng_ui_set_hint("SAVED STATE NOT LOADED: IT IS FROM ANOTHER VERSION OF THE GAME", 60 * 4); return 0; }
        if (eng_ss_after_load) eng_ss_after_load();
        eng_ui_set_hint("STATE LOADED (F4)", 60 * 2);
        return 1;
    }
    return 0;
}

#ifndef ENG_SS_NO_RR
/* the start of rr_tick (engine/ss22_run.c, raverace/src/rr_main.c): only outside the interrupt handlers -- their C frames would be gone */
void eng_ss_tick_point(void)
{
    extern uint32_t rr_frame, *rr_pc_src; extern int rr_in_irq;   /* (the running instruction: engine/lift_cpu.c) */
    if (eng_ss_point(!rr_in_irq, eng_ss_jb_set, rr_frame, *rr_pc_src))
        __builtin_longjmp(eng_ss_jb, 1);                  /* to the host, which carries on at the saved instruction (rr_ss_resume) */
}
#endif

/* File > Save state / Load state, F5 / F4 (engine/ss22_run.c sets the menu's hooks: a game not linked to other cabinets) */
#define STATE_FILE "savestate.state"
void eng_ss_ui_save(void) { eng_ss_request(STATE_FILE); }
void eng_ss_ui_load(void)
{
    FILE *f = fopen(STATE_FILE, "rb");
    if (!f) { eng_ui_set_hint("NO SAVED STATE YET: F5 SAVES ONE", 60 * 3); return; }
    fclose(f);
    eng_ss_load_request(STATE_FILE);
}
