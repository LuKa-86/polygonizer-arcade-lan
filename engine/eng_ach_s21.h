#ifndef ENG_ACH_S21_H
#define ENG_ACH_S21_H
/* Recomp Achievements, what the System 21 games' s21_ach.h share: the game's RAM as the master 68000 sees it (0x100000 its own work RAM, 0x900000 the RAM it
 * shares with the slave; cpu 1: the slave's own at 0x100000 up) */
#include <stdint.h>
#include "eng_ach_host.h"
#include "eng_achieve.h"
#include "eng_poke.h"
uint32_t s21_bus_read(int cpu, uint32_t a, int size);
void s21_bus_write(int cpu, uint32_t a, int size, uint32_t v);
static inline uint32_t s21_m(uint32_t a, int size) { return s21_bus_read(0, a, size); }
static void s21_ach_poke(uint32_t a, int size, uint32_t v) { s21_bus_write((int)(a >> 28), a & 0xFFFFFF, size, v); }   /* a test's address: 1....... = the slave's */
#endif
