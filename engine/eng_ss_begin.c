/* eng_ss_begin.c -- SAVE STATES (eng_savestate.c): the start of the game's own static data. engine.cmake links it FIRST of the emulation
 * objects (eng_ss_end.c last): the linker lays .data and .bss out in input order, so what is between the markers is the emulated
 * machine -- and nothing of SDL's, OpenGL's or the C library's. */
char eng_ss_data_begin[16] = { 1 };
char eng_ss_bss_begin[16];
