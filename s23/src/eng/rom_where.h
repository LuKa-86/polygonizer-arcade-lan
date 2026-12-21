/* rom_where.h -- THE PLAYER'S ROM ZIPS, WHERE THEY ARE. The launcher (launcher/src/launcher.c) finds them in the player's own ROMs folder and names them in
 * N22_ROM_ZIPS (one full path a line, UTF-8): a game unpacks straight from there, so no zip is copied beside it. If chips are still missing the game writes
 * their names to the file N22_ROM_REPORT says and closes, and the launcher shows them; on its own (no launcher) it shows its message as before.
 * Header only, for every ROM unpacker: engine/romzip.c, System 23's copy, raverace/src/rr_romzip.c, src/rom_zip.c. */
#ifndef ROM_WHERE_H
#define ROM_WHERE_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <wchar.h>
__declspec(dllimport) int __stdcall MultiByteToWideChar(unsigned, unsigned long, const char *, int, wchar_t *, int);
#endif
/* the i-th zip named; false after the last */
static inline int rom_given(int i, char *out, size_t n)
{
    const char *e = getenv("N22_ROM_ZIPS");
#ifdef _WIN32
    static char u[16384]; static int got;      /* the narrow environment loses letters outside the PC's own alphabet: the wide one, as UTF-8 */
    if (!got) { got = 1; const wchar_t *w = _wgetenv(L"N22_ROM_ZIPS"); size_t o = 0; for (; w && *w && o + 4 < sizeof u; w++) { unsigned c = *w; if (c >= 0xD800 && c < 0xDC00 && w[1]) { c = 0x10000 + ((c - 0xD800) << 10) + (w[1] - 0xDC00u); w++; }
        if (c < 0x80) u[o++] = (char)c; else if (c < 0x800) { u[o++] = (char)(0xC0 | c >> 6); u[o++] = (char)(0x80 | (c & 63)); } else if (c < 0x10000) { u[o++] = (char)(0xE0 | c >> 12); u[o++] = (char)(0x80 | (c >> 6 & 63)); u[o++] = (char)(0x80 | (c & 63)); }
        else { u[o++] = (char)(0xF0 | c >> 18); u[o++] = (char)(0x80 | (c >> 12 & 63)); u[o++] = (char)(0x80 | (c >> 6 & 63)); u[o++] = (char)(0x80 | (c & 63)); } } }
    e = u;
#endif
    for (; e && *e; e += strcspn(e, "\n"), e += *e == '\n') { const size_t l = strcspn(e, "\n"); if (l && i-- == 0) { snprintf(out, n, "%.*s", (int)l, e); return l < n; } }
    return 0;
}
static inline FILE *rom_open(const char *path)          /* to read; the path as this program has it, or in UTF-8 */
{
    FILE *f = fopen(path, "rb");
#ifdef _WIN32
    if (!f) { wchar_t w[2048]; if (MultiByteToWideChar(65001, 0, path, -1, w, 2048)) f = _wfopen(w, L"rb"); }
#endif
    return f;
}
/* what is missing, for the launcher: begin (NULL: nobody asked), a name a line, end -- which leaves the program */
static inline FILE *rom_report(void) { const char *p = getenv("N22_ROM_REPORT"); return p && *p ? fopen(p, "w") : NULL; }
static inline void rom_report_end(FILE *f) { fclose(f); fflush(NULL); exit(2); }
#endif
