/* eng_build_id.h -- a fingerprint of the running program (its own file's bytes), stored in a save state: only the very same build may load it. The sizes
 * alone are not enough: two builds can have equal ones with their code elsewhere, and such a load crashed (Gunmen Wars, 27 Dec 2026). */
#ifndef ENG_BUILD_ID_H
#define ENG_BUILD_ID_H
#include <stdint.h>
#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
#endif
static uint64_t eng_build_id(void)
{
    static uint64_t id; if (id) return id;
    FILE *f = NULL;
#ifdef _WIN32
    wchar_t p[1024]; const DWORD n = GetModuleFileNameW(NULL, p, 1024); if (n && n < 1024) f = _wfopen(p, L"rb");
#else
    f = fopen("/proc/self/exe", "rb");
#endif
    uint64_t h = 0xCBF29CE484222325ULL, b[512]; size_t k;
    if (f) { while ((k = fread(b, 8, 512, f)) > 0) for (size_t i = 0; i < k; i++) { h = (h ^ b[i]) * 0x100000001B3ULL; h ^= h >> 29; } fclose(f); }
    return id = h ? h : 1;                       /* (file not readable: one fixed value, the size check alone as before) */
}
#endif
