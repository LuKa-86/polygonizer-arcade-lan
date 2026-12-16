# 500 GP (Namco, 1998) — Super System 23

> Namco, 1998 · Super System 23 · links up to 4 cabinets · [player's guide](../docs/GUIDE.md)

A port of 500 GP to the System 23 host in `../s23`. The game program (R4650 MIPS) is translated from **your** ROM with Ghidra:
the lifted C (`gen/gp500_lifted_*.c`) and every ROM-derived file stay out of the repository.
The two H8 programs (the sub-CPU and the FCA-1 I/O board) are translated at build time.

## Build

    N22TOOLS=/path/to/tools ./build.sh /path/to/500gp.zip [/path/to/namco_fca10.zip]
    ./build/500gp --window 2

`namco_fca10.zip` (asc3_io-c.ic14, the newer FCA-1 I/O program) is optional. `500gp.zip` already holds asc3_io-c1.ic14,
which is used first.

## Controls (keyboard / pad)

| | keyboard | pad |
|---|---|---|
| throttle | Up (or X) | right trigger (or A) |
| brake | Down (or Z) | left trigger (or B) |
| bank (lean) | Left / Right (or A / D) | left stick (or d-pad) |
| start / coin | 1 / 5 | Start / Back |
| view change | V (or C) | Y |
| tank (fuel) | T | X |
| select up / down | PgUp / PgDn (or W / S) | d-pad up / down |
| service / test | 9 / F2 | |

The controls are analog, like the cabinet's: throttle grip, brake lever and bank sensor.
Calibrate them once in the test menu (F2) the first time, like on the cabinet.

## Options (Esc menu)

- **500GP Display Options > Wide sides** (on by default): the trackside scenery across the whole widescreen picture. Off = the
  arcade, which keeps only what lies inside the 4:3 view, so in widescreen objects pop in at the side edges. `wide_sides = 0 / 1`
  in 500gp.cfg.
- **Display > Depth "exact"**: figures standing behind the pit wall stay behind it (with the default order, the official on
  the Jerez grid shows in front of the wall's namco board).
