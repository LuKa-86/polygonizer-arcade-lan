/* win_power.h -- Windows may run a program it thinks can wait in low power (EcoQoS): a frame then takes two to three times as long, more than there
 * is time for, and the sound runs dry. The games ask out of it, and for a little more priority. Called once at start-up, after the log is open:
 * engine/win_startup.c (System 21, Super 22), raverace/src/rr_win.c, src/main.c (Prop Cycle). System 23 has its own (s23/src/s23_window.c). */
#ifndef ENG_WIN_POWER_H
#define ENG_WIN_POWER_H
#ifdef _WIN32
#include <stdio.h>
#include <windows.h>
static inline void eng_win_full_power(void)
{
    typedef struct { ULONG version, control, state; } throttling;
    typedef BOOL (WINAPI *set_info)(HANDLE, int, LPVOID, DWORD);
    set_info si = (set_info)(void (*)(void))GetProcAddress(GetModuleHandleA("kernel32.dll"), "SetProcessInformation");   /* older Windows: not there, skipped */
    throttling st = { 1, 0x1 | 0x4, 0 };             /* EXECUTION_SPEED | IGNORE_TIMER_RESOLUTION, both off */
    const BOOL full = si && si(GetCurrentProcess(), 4 /* ProcessPowerThrottling */, &st, sizeof st);
    SetPriorityClass(GetCurrentProcess(), ABOVE_NORMAL_PRIORITY_CLASS);
    fprintf(stderr, "[HOST] low-power running %s\n", full ? "refused" : "could not be refused");
}
#endif
#endif
