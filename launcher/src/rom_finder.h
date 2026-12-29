/* rom_finder.h -- ROM FILES RECOGNISED BY WHAT IS IN THEM. A game wants MAME's zips by name; a player may have them renamed, merged with other versions, unpacked
 * in folders, or as .7z. romlist.txt (beside the launcher, in advanced) has every file's checksum and size; every zip's directory in the ROMs folder is read, every loose
 * file of a fitting size is summed, and a set that is not there as MAME has it is put together as a proper zip in "found roms" beside the launcher. The player's own
 * files are only read. The games know nothing of this: they are handed the zip as usual (engine/rom_where.h).
 * Runs on a thread of its own (a big collection takes a while); RF.state tells the screen. Paths are UTF-8. */
#ifndef ROM_FINDER_H
#define ROM_FINDER_H
#include <stdint.h>
#ifdef _WIN32
#define RF_SEP "\\"
#else
#define RF_SEP "/"
#endif
#define RF_CHIPS 2400
#define RF_SETS 80
typedef struct { uint32_t crc, size; int set; char name[56]; int src; bool opt, named; } rf_chip;       /* src: into rf_src, -1 not found; opt: the game does without it; named: in a zip that has MAME's name */
typedef struct { char *path; uint32_t off, csize; int method; } rf_source;             /* method -1: a loose file */
static rf_chip rf_c[RF_CHIPS]; static int rf_nc; static int rf_by[RF_CHIPS];           /* rf_by: sorted by checksum */
static struct { char name[32]; int first, n; } rf_set[RF_SETS]; static int rf_ns;
static rf_source rf_src[RF_CHIPS]; static int rf_nsrc;
static struct { SDL_atomic_t state, files, stop, shut; char now[80]; } RF;                      /* state: 0 idle, 1 at work, 2 finished; shut: .7z files this PC could not open */

static FILE *rf_open(const char *p, const char *mode)
{
#ifdef _WIN32
    wchar_t w[2048], m[8]; if (!MultiByteToWideChar(CP_UTF8, 0, p, -1, w, 2048) || !MultiByteToWideChar(CP_UTF8, 0, mode, -1, m, 8)) return NULL; return _wfopen(w, m);
#else
    return fopen(p, mode);
#endif
}
static uint32_t rf_crc(uint32_t c, const unsigned char *b, size_t n)
{
    static uint32_t t[8][256]; if (!t[0][1]) { for (uint32_t i = 0; i < 256; i++) { uint32_t v = i; for (int k = 0; k < 8; k++) v = v & 1 ? v >> 1 ^ 0xEDB88320u : v >> 1; t[0][i] = v; }
        for (int k = 1; k < 8; k++) for (int i = 0; i < 256; i++) t[k][i] = t[k - 1][i] >> 8 ^ t[0][t[k - 1][i] & 255]; }
    c = ~c;
    for (; n >= 8; n -= 8, b += 8) { const uint32_t a = c ^ (b[0] | b[1] << 8 | b[2] << 16 | (uint32_t)b[3] << 24); c = t[7][a & 255] ^ t[6][a >> 8 & 255] ^ t[5][a >> 16 & 255] ^ t[4][a >> 24] ^ t[3][b[4]] ^ t[2][b[5]] ^ t[1][b[6]] ^ t[0][b[7]]; }
    while (n--) c = c >> 8 ^ t[0][(c ^ *b++) & 255];
    return ~c;
}
static int rf_cmp(const void *a, const void *b) { const uint32_t x = rf_c[*(const int *)a].crc, y = rf_c[*(const int *)b].crc; return x < y ? -1 : x > y; }
static bool rf_load(const char *list)
{
    if (rf_nc) return true;
    FILE *f = rf_open(list, "r"); if (!f) return false; char l[160];
    while (fgets(l, sizeof l, f)) {
        l[strcspn(l, "\r\n")] = 0; if (*l == '#' || !*l) continue;
        if (*l == '[') { if (rf_ns >= RF_SETS) break; l[strcspn(l, "]")] = 0; snprintf(rf_set[rf_ns].name, sizeof rf_set[0].name, "%.31s", l + 1); rf_set[rf_ns].first = rf_nc; rf_set[rf_ns++].n = 0; continue; }
        unsigned c, s; char n[56]; const bool opt = *l == '?'; if (!rf_ns || rf_nc >= RF_CHIPS || sscanf(l + opt, "%x %u %55[^\n]", &c, &s, n) != 3 || strpbrk(n, "/\\:")) continue;
        rf_chip *h = &rf_c[rf_nc]; h->crc = c; h->size = s; h->set = rf_ns - 1; h->src = -1; h->opt = opt; snprintf(h->name, sizeof h->name, "%s", n); rf_by[rf_nc] = rf_nc; rf_nc++; rf_set[rf_ns - 1].n++;
    }
    fclose(f); qsort(rf_by, (size_t)rf_nc, sizeof *rf_by, rf_cmp); return rf_nc > 0;
}
static int rf_find_set(const char *z) { const size_t n = strcspn(z, "."); for (int i = 0; i < rf_ns; i++) if (strlen(rf_set[i].name) == n && !SDL_strncasecmp(rf_set[i].name, z, n)) return i; return -1; }
/* these bytes are here: every chip that is them gets the place, unless it has one */
static void rf_have(uint32_t crc, uint32_t size, const char *path, uint32_t off, uint32_t csize, int method)
{
    int lo = 0, hi = rf_nc, s = -1; while (lo < hi) { const int m = (lo + hi) / 2; if (rf_c[rf_by[m]].crc < crc) lo = m + 1; else hi = m; }
    for (; lo < rf_nc && rf_c[rf_by[lo]].crc == crc; lo++) { rf_chip *h = &rf_c[rf_by[lo]]; if (h->size != size || h->src >= 0) continue;
        if (s < 0) { if (rf_nsrc >= RF_CHIPS || !(rf_src[rf_nsrc].path = SDL_strdup(path))) return; rf_src[rf_nsrc].off = off; rf_src[rf_nsrc].csize = csize; rf_src[rf_nsrc].method = method; s = rf_nsrc++; }
        h->src = s; }
}
static unsigned rf_u16(const unsigned char *p) { return p[0] | p[1] << 8; }
static uint32_t rf_u32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
typedef void (*rf_entry)(uint32_t crc, uint32_t size, const char *path, uint32_t off, uint32_t csize, int method);
/* a zip's directory; false: not a zip that can be read (ponytail: archives of 4 GB and more (ZIP64) are passed over; the games' own unpacker reads one that is named right) */
static bool rf_zip(const char *path, rf_entry fn)
{
    FILE *f = rf_open(path, "rb"); if (!f) return false; static unsigned char tail[65557]; bool ok = false; unsigned char *d = NULL;
    fseek(f, 0, SEEK_END); const long len = ftell(f); const long n = len < (long)sizeof tail ? len : (long)sizeof tail;
    if (n >= 22 && fseek(f, len - n, SEEK_SET) == 0 && fread(tail, 1, (size_t)n, f) == (size_t)n) for (long i = n - 22; i >= 0; i--) if (rf_u32(tail + i) == 0x06054B50u) {
        const uint32_t dl = rf_u32(tail + i + 12), at = rf_u32(tail + i + 16);
        if (dl && dl < (64u << 20) && (long)at >= 0 && (uint64_t)at + dl <= (uint64_t)len && (d = malloc(dl)) && fseek(f, (long)at, SEEK_SET) == 0 && fread(d, 1, dl, f) == dl) {
            ok = true;
            for (uint32_t p = 0; p + 46 <= dl && rf_u32(d + p) == 0x02014B50u; p += 46 + rf_u16(d + p + 28) + rf_u16(d + p + 30) + rf_u16(d + p + 32)) {
                const int m = (int)rf_u16(d + p + 10); if (!(rf_u16(d + p + 8) & 1) && (m == 0 || m == 8)) fn(rf_u32(d + p + 16), rf_u32(d + p + 24), path, rf_u32(d + p + 42), rf_u32(d + p + 20), m); }
        }
        break;
    }
    free(d); fclose(f); return ok;
}
static void rf_loose(const char *path, uint32_t size)
{
    bool want = false; for (int i = 0; i < rf_nc && !want; i++) want = rf_c[i].size == size && rf_c[i].src < 0; if (!want) return;
    FILE *f = rf_open(path, "rb"); if (!f) return; static unsigned char b[1 << 16]; uint32_t c = 0, got = 0; size_t n;
    while ((n = fread(b, 1, sizeof b, f)) > 0) { c = rf_crc(c, b, n); got += (uint32_t)n; } fclose(f);
    if (got == size) rf_have(c, size, path, 0, size, -1);
}
static char rf_7z[64][1024]; static int rf_n7z;
static void rf_file(const char *path, const char *name, uint64_t size)
{
    const size_t n = strlen(name); SDL_AtomicAdd(&RF.files, 1);
    if (n > 4 && !SDL_strcasecmp(name + n - 4, ".zip")) rf_zip(path, rf_have);
    else if (n > 3 && !SDL_strcasecmp(name + n - 3, ".7z")) { if (rf_n7z < 64 && strlen(path) < 1024 && (rf_find_set(name) >= 0 || rf_n7z < 40)) snprintf(rf_7z[rf_n7z++], 1024, "%s", path); }
    else if (size && size <= (64u << 20)) rf_loose(path, (uint32_t)size);
}
static void rf_walk(const char *dir, int deep)
{
    char sub[1024]; if (deep > 6 || SDL_AtomicGet(&RF.stop) || SDL_AtomicGet(&RF.files) > 200000) return;
#ifdef _WIN32
    wchar_t w[1100]; WIN32_FIND_DATAW d; char name[800]; snprintf(sub, sizeof sub, "%s\\*", dir); MultiByteToWideChar(CP_UTF8, 0, sub, -1, w, 1100);
    HANDLE h = FindFirstFileW(w, &d); if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (d.cFileName[0] == '.') continue; const bool folder = d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY; if (folder && d.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue;
        WideCharToMultiByte(CP_UTF8, 0, d.cFileName, -1, name, sizeof name, NULL, NULL); if ((size_t)snprintf(sub, sizeof sub, "%s\\%s", dir, name) >= sizeof sub) continue;
        if (folder) rf_walk(sub, deep + 1); else rf_file(sub, name, (uint64_t)d.nFileSizeHigh << 32 | d.nFileSizeLow);
    } while (!SDL_AtomicGet(&RF.stop) && FindNextFileW(h, &d));
    FindClose(h);
#else
    DIR *h = opendir(dir); if (!h) return; struct dirent *e; struct stat st;
    while (!SDL_AtomicGet(&RF.stop) && (e = readdir(h)) != NULL) {
        if (e->d_name[0] == '.' || (size_t)snprintf(sub, sizeof sub, "%s/%s", dir, e->d_name) >= sizeof sub || lstat(sub, &st) != 0) continue;
        if (S_ISLNK(st.st_mode) && (stat(sub, &st) != 0 || S_ISDIR(st.st_mode))) continue;
        if (S_ISDIR(st.st_mode)) rf_walk(sub, deep + 1); else if (S_ISREG(st.st_mode)) rf_file(sub, e->d_name, (uint64_t)st.st_size);
    }
    closedir(h);
#endif
}
/* the set as a zip of MAME's names, each file copied as it is packed: the number of files, 0 when it could not be written */
static void rf_p32(unsigned char *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (unsigned char)(v >> 8 * i); }
static int rf_write(int set, const char *out)
{
    char tmp[1100]; snprintf(tmp, sizeof tmp, "%s.part", out); FILE *o = rf_open(tmp, "wb"); if (!o) return 0;
    static unsigned char dir[RF_CHIPS * 104], b[1 << 16]; size_t dl = 0; uint32_t at = 0; int n = 0; bool ok = true;
    for (int i = rf_set[set].first; ok && i < rf_set[set].first + rf_set[set].n; i++) {
        const rf_chip *h = &rf_c[i]; if (h->src < 0) continue; const rf_source *s = &rf_src[h->src]; FILE *f = rf_open(s->path, "rb"); if (!f) continue;
        unsigned char l[30]; long from = 0; const size_t nl = strlen(h->name);
        if (s->method >= 0) { if (fseek(f, (long)s->off, SEEK_SET) || fread(l, 1, 30, f) != 30 || rf_u32(l) != 0x04034B50u) { fclose(f); continue; } from = (long)s->off + 30 + (long)rf_u16(l + 26) + (long)rf_u16(l + 28); }
        if (fseek(f, from, SEEK_SET)) { fclose(f); continue; }
        unsigned char c[46]; memset(c, 0, sizeof c); rf_p32(c, 0x02014B50u); c[4] = c[6] = 20; c[10] = s->method > 0 ? 8 : 0; c[14] = 0x21; rf_p32(c + 16, h->crc); rf_p32(c + 20, s->csize); rf_p32(c + 24, h->size); c[28] = (unsigned char)nl; rf_p32(c + 42, at);
        memset(l, 0, sizeof l); rf_p32(l, 0x04034B50u); memcpy(l + 4, c + 6, 24); 
        ok = fwrite(l, 1, 30, o) == 30 && fwrite(h->name, 1, nl, o) == nl;
        uint32_t left = s->csize; while (ok && left) { const size_t k = left < sizeof b ? left : sizeof b; ok = fread(b, 1, k, f) == k && fwrite(b, 1, k, o) == k; left -= (uint32_t)k; }
        fclose(f); memcpy(dir + dl, c, 46); memcpy(dir + dl + 46, h->name, nl); dl += 46 + nl; at += 30 + (uint32_t)nl + s->csize; n++;
    }
    unsigned char e[22]; memset(e, 0, sizeof e); rf_p32(e, 0x06054B50u); e[8] = e[10] = (unsigned char)n; e[9] = e[11] = (unsigned char)(n >> 8); rf_p32(e + 12, (uint32_t)dl); rf_p32(e + 16, at);
    ok = ok && n && fwrite(dir, 1, dl, o) == dl && fwrite(e, 1, 22, o) == 22; ok = fclose(o) == 0 && ok;
#ifdef _WIN32
    wchar_t a[1100], z[1100]; MultiByteToWideChar(CP_UTF8, 0, tmp, -1, a, 1100); MultiByteToWideChar(CP_UTF8, 0, out, -1, z, 1100); ok = ok && MoveFileExW(a, z, MOVEFILE_REPLACE_EXISTING); if (!ok) DeleteFileW(a);
#else
    ok = ok && rename(tmp, out) == 0; if (!ok) remove(tmp);
#endif
    return ok ? n : 0;
}
static int rf_missing(int set) { int n = 0; for (int i = rf_set[set].first; i < rf_set[set].first + rf_set[set].n; i++) n += rf_c[i].src < 0 && !rf_c[i].opt; return n; }
/* a .7z unpacked into a folder by what the system has: Windows 10 and later have tar.exe, which reads them; Linux 7z or bsdtar */
static bool rf_un7z(const char *z, const char *to)
{
#ifdef _WIN32
    char c[2400]; wchar_t w[2400]; wchar_t sys[MAX_PATH]; char s8[MAX_PATH * 3]; GetSystemDirectoryW(sys, MAX_PATH); WideCharToMultiByte(CP_UTF8, 0, sys, -1, s8, sizeof s8, NULL, NULL);
    if (strchr(z, '"') || strchr(to, '"')) return false;
    snprintf(c, sizeof c, "\"%s\\tar.exe\" -xf \"%s\" -C \"%s\"", s8, z, to); MultiByteToWideChar(CP_UTF8, 0, c, -1, w, 2400);
    STARTUPINFOW si = { sizeof si }; PROCESS_INFORMATION pi; if (!CreateProcessW(NULL, w, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) return false;
    DWORD x = 1; if (WaitForSingleObject(pi.hProcess, 180000) != WAIT_OBJECT_0) TerminateProcess(pi.hProcess, 1); GetExitCodeProcess(pi.hProcess, &x); CloseHandle(pi.hProcess); CloseHandle(pi.hThread); return x == 0;
#else
    static const char *const how[4] = { "7z", "7za", "7zr", "bsdtar" }; char o[1100]; snprintf(o, sizeof o, "-o%s", to);
    for (int i = 0; i < 4; i++) { const pid_t p = fork(); int st = 1; if (p < 0) return false;
        if (!p) { FILE *q = freopen("/dev/null", "w", stdout); q = freopen("/dev/null", "w", stderr); (void)q; if (i < 3) execlp(how[i], how[i], "x", "-y", o, z, (char *)NULL); else execlp(how[i], how[i], "-xf", z, "-C", to, (char *)NULL); _exit(127); }
        waitpid(p, &st, 0); if (WIFEXITED(st) && WEXITSTATUS(st) == 0) return true; }
    return false;
#endif
}
/* WHAT IS TO BE DONE, set by the screen's thread before the start: per set, the zips found by name that serve it (its own, its companions) */
typedef struct { int set; char zips[4][1024]; int nz; int state, miss; } rf_job;      /* state: 0 not looked at, 1 as it should be, 2 put together, 3 files missing (miss) */
static rf_job rf_j[RF_SETS]; static int rf_nj; static char rf_in[1024], rf_out[1024]; static int rf_mark;
static void rf_named(uint32_t crc, uint32_t size, const char *p, uint32_t off, uint32_t cs, int m) { (void)p; (void)off; (void)cs; (void)m; for (int i = rf_set[rf_mark].first; i < rf_set[rf_mark].first + rf_set[rf_mark].n; i++) if (rf_c[i].crc == crc && rf_c[i].size == size) rf_c[i].named = true; }
static void rf_rmdir(const char *dir)                    /* only ever the folder made below for the .7z files */
{
#ifdef _WIN32
    char p[1100], q[1100]; wchar_t w[1100]; WIN32_FIND_DATAW d; char n[800]; snprintf(p, sizeof p, "%s\\*", dir); MultiByteToWideChar(CP_UTF8, 0, p, -1, w, 1100); HANDLE h = FindFirstFileW(w, &d);
    if (h != INVALID_HANDLE_VALUE) { do { if (!wcscmp(d.cFileName, L".") || !wcscmp(d.cFileName, L"..") || d.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue; WideCharToMultiByte(CP_UTF8, 0, d.cFileName, -1, n, sizeof n, NULL, NULL); snprintf(q, sizeof q, "%s\\%s", dir, n);
        if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) rf_rmdir(q); else { MultiByteToWideChar(CP_UTF8, 0, q, -1, w, 1100); DeleteFileW(w); } } while (FindNextFileW(h, &d)); FindClose(h); }
    MultiByteToWideChar(CP_UTF8, 0, dir, -1, w, 1100); RemoveDirectoryW(w);
#else
    char q[1100]; DIR *h = opendir(dir); struct dirent *e; struct stat st; if (h) { while ((e = readdir(h)) != NULL) { if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue; snprintf(q, sizeof q, "%s/%s", dir, e->d_name);
        if (lstat(q, &st) == 0 && S_ISDIR(st.st_mode)) rf_rmdir(q); else remove(q); } closedir(h); }
    rmdir(dir);
#endif
}
static void rf_mkdir(const char *d)
{
#ifdef _WIN32
    wchar_t w[1100]; MultiByteToWideChar(CP_UTF8, 0, d, -1, w, 1100); CreateDirectoryW(w, NULL);
#else
    mkdir(d, 0755);
#endif
}
static int rf_work(void *u)
{
    (void)u; char p[1100], tmp[1100]; int left = 0;
    for (int i = 0; i < rf_nj; i++) { rf_job *j = &rf_j[i]; rf_mark = j->set; for (int k = 0; k < j->nz; k++) rf_zip(j->zips[k], rf_named);
        bool all = true; for (int c = rf_set[j->set].first; c < rf_set[j->set].first + rf_set[j->set].n; c++) all &= rf_c[c].named || rf_c[c].opt; j->state = all ? 1 : 0; left += !all; }
    if (left && *rf_in) { SDL_AtomicSet(&RF.shut, 0);
        snprintf(RF.now, sizeof RF.now, "Looking inside the files"); rf_walk(rf_in, 0);
        int still = 0; for (int i = 0; i < rf_nj; i++) still += !rf_j[i].state && rf_missing(rf_j[i].set);
        rf_mkdir(rf_out); snprintf(tmp, sizeof tmp, "%s" RF_SEP "unpacking", rf_out);
        for (int z = 0; z < rf_n7z && still && !SDL_AtomicGet(&RF.stop); z++) {      /* what is still missing may be in a .7z: one at a time, the finds put together before it goes */
            const char *nm = strrchr(rf_7z[z], RF_SEP[0]); snprintf(RF.now, sizeof RF.now, "Unpacking %.60s", nm ? nm + 1 : rf_7z[z]); rf_mkdir(tmp);
            if (rf_un7z(rf_7z[z], tmp)) { rf_walk(tmp, 1);
                for (int i = 0; i < rf_nj; i++) { rf_job *j = &rf_j[i]; if (j->state || rf_missing(j->set)) continue; snprintf(p, sizeof p, "%s" RF_SEP "%s.zip", rf_out, rf_set[j->set].name); if (rf_write(j->set, p)) { j->state = 2; still--; } }
                for (int c = 0; c < rf_nc; c++) if (rf_c[c].src >= 0 && !strncmp(rf_src[rf_c[c].src].path, tmp, strlen(tmp))) rf_c[c].src = -1; }
            else SDL_AtomicAdd(&RF.shut, 1);      /* (ponytail: a set split over two .7z files is not joined) */
            rf_rmdir(tmp);
        }
        for (int i = 0; i < rf_nj && !SDL_AtomicGet(&RF.stop); i++) { rf_job *j = &rf_j[i]; if (j->state) continue; j->miss = rf_missing(j->set);
            snprintf(p, sizeof p, "%s" RF_SEP "%s.zip", rf_out, rf_set[j->set].name); snprintf(RF.now, sizeof RF.now, "Putting %.40s together", rf_set[j->set].name); j->state = !j->miss && rf_write(j->set, p) ? 2 : 3; }
    } else for (int i = 0; i < rf_nj; i++) if (!rf_j[i].state) { rf_j[i].state = 3; rf_j[i].miss = rf_set[rf_j[i].set].n; }
    for (int i = 0; i < rf_nsrc; i++) SDL_free(rf_src[i].path);
    rf_nsrc = rf_n7z = 0; for (int c = 0; c < rf_nc; c++) rf_c[c].src = -1, rf_c[c].named = false;
    SDL_AtomicSet(&RF.state, 2); return 0;
}
static bool rf_start(const char *in, const char *out)   /* rf_j filled in */
{
    snprintf(rf_in, sizeof rf_in, "%s", in); snprintf(rf_out, sizeof rf_out, "%s", out); SDL_AtomicSet(&RF.files, 0); SDL_AtomicSet(&RF.stop, 0); SDL_AtomicSet(&RF.state, 1); RF.now[0] = 0;
    SDL_Thread *t = SDL_CreateThread(rf_work, "rom finder", NULL); if (!t) { SDL_AtomicSet(&RF.state, 0); return false; } SDL_DetachThread(t); return true;
}
/* FIND THEM FOR ME: every drive (Linux: the home folder and what is plugged in), for the folder that holds most of the zips the games use, by name; two folders deep
 * counts for the one above (collections with a folder a set). System folders are passed over; it gives up after a minute and a half */
static char rf_pc[1024]; static int rf_pc_n; static Uint64 rf_pc_end; static char rf_skip[1024];
static int rf_pc_walk(const char *dir, int deep, int *below)      /* the zips in it; below: with its folders' */
{
    static const char *const no[] = { "Windows", "Program Files", "Program Files (x86)", "ProgramData", "AppData", "node_modules", "found-roms", "System Volume Information", "proc", "sys" };
    char sub[1024]; int own = 0, kids = 0; *below = 0; if (deep > 7 || SDL_AtomicGet(&RF.stop) || SDL_GetTicks64() > rf_pc_end || !strcmp(dir, rf_skip)) return 0;
#ifdef _WIN32
    wchar_t w[1100]; WIN32_FIND_DATAW d; char name[800]; snprintf(sub, sizeof sub, "%s\\*", dir); MultiByteToWideChar(CP_UTF8, 0, sub, -1, w, 1100); HANDLE h = FindFirstFileW(w, &d); if (h == INVALID_HANDLE_VALUE) return 0;
    do { const bool folder = d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY; if (d.cFileName[0] == '.' || d.cFileName[0] == '$' || (folder && d.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) continue; WideCharToMultiByte(CP_UTF8, 0, d.cFileName, -1, name, sizeof name, NULL, NULL);
#else
    DIR *h = opendir(dir); if (!h) return 0; struct dirent *e; struct stat st;
    while ((e = readdir(h)) != NULL) { const char *name = e->d_name; if (*name == '.' || (size_t)snprintf(sub, sizeof sub, "%s/%s", dir, name) >= sizeof sub || lstat(sub, &st) || S_ISLNK(st.st_mode)) continue; const bool folder = S_ISDIR(st.st_mode);
#endif
        SDL_AtomicAdd(&RF.files, 1);
        if (!folder) { const char *x = strrchr(name, '.'); own += x && (!SDL_strcasecmp(x, ".zip") || !SDL_strcasecmp(x, ".7z")) && rf_find_set(name) >= 0; continue; }
        bool skip = false; for (size_t i = 0; i < sizeof no / sizeof *no; i++) skip |= !SDL_strcasecmp(name, no[i]);
        if (skip || (size_t)snprintf(sub, sizeof sub, "%s" RF_SEP "%s", dir, name) >= sizeof sub) continue;
        int b; rf_pc_walk(sub, deep + 1, &b); kids += b;
#ifdef _WIN32
    } while (FindNextFileW(h, &d));
    FindClose(h);
#else
    }
    closedir(h);
#endif
    *below = own; if (deep && own + kids > rf_pc_n) { rf_pc_n = own + kids; snprintf(rf_pc, sizeof rf_pc, "%s", dir); }
    if (!deep && own > rf_pc_n) { rf_pc_n = own; snprintf(rf_pc, sizeof rf_pc, "%s", dir); }
    return own;
}
static int rf_pc_work(void *u)
{
    (void)u; int b; rf_pc[0] = 0; rf_pc_n = 0; rf_pc_end = SDL_GetTicks64() + 90000;
#ifdef _WIN32
    const DWORD m = GetLogicalDrives(); for (int i = 0; i < 26; i++) { char r[8] = "A:"; r[0] = (char)('A' + i); if (!(m >> i & 1)) continue; const UINT t = GetDriveTypeA((char[]){ r[0], ':', '\\', 0 }); if (t != DRIVE_FIXED && t != DRIVE_REMOVABLE) continue;
        snprintf(RF.now, sizeof RF.now, "Searching drive %s", r); rf_pc_walk(r, 0, &b); }
#else
    const char *const at[] = { getenv("HOME"), "/run/media", "/media", "/mnt" }; for (int i = 0; i < 4; i++) if (at[i]) { snprintf(RF.now, sizeof RF.now, "Searching %.60s", at[i]); rf_pc_walk(at[i], 0, &b); }
#endif
    SDL_AtomicSet(&RF.state, 2); return 0;
}
#endif
