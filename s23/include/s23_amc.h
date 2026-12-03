/* s23_amc.h -- the Motocross Go! AMC board on the System 23 host (src/s23_amc.c): a second JVS board behind the ASCA-3 */
#ifndef S23_AMC_H
#define S23_AMC_H
#include <stdint.h>
#include <stddef.h>
#include "f2mc_cpu.h"

enum { S23_AMC_SENSE_NONE, S23_AMC_SENSE_UNINIT, S23_AMC_SENSE_INIT };   /* its JVS sense, as the ASCA-3 in front of it sees it */

/* rom: mg1prog0a.3a (128 KB); start_cycle: the I/O board clock now; tx: a byte the AMC puts on the JVS bus, ending at `at` (I/O cycles) */
int s23_amc_init(const uint8_t *rom, size_t n, int64_t start_cycle, void (*tx)(uint8_t byte, int64_t at));
void s23_amc_run(int64_t target);             /* run to that I/O-board cycle */
void s23_amc_rx(uint8_t byte, int64_t at);    /* a byte on the JVS bus ending at `at` */
int s23_amc_sense(void);
int s23_amc_present(void);
uint8_t s23_amc_output(int k);
double s23_amc_force(void);                   /* the handlebar motor for a force-feedback wheel, -1..1 */
int s23_amc_motor_duty(void);                /* 0: the motor (PPG duty / flags), 1: analog output 1 */
void s23_amc_report(void);
void s23_amc_trap(f2mc_cpu *c);
void s23_amc_exec(f2mc_cpu *c);
int s23_amc_check(const uint8_t *rom, uint32_t n);
f2mc_cpu *s23_amc_cpu(void);
extern void (*s23_amc_exec_hook)(f2mc_cpu *c);   /* dev builds: run an oracle instead of the translation */
#endif
