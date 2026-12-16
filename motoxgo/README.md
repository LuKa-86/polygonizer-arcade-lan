# Motocross Go! for PC

> Namco, 1997 · System 23 · links up to 4 cabinets · [player's guide](../docs/GUIDE.md)

Namco's 1997 arcade motocross game **Motocross Go!** (System 23), rebuilt to run natively on a PC on this fork's shared System 23 host
(`../s23`, with Angler King, Gunmen Wars, Panic Park, Downhill Bikers...): the game's own programs -- the MIPS main CPU, the H8
sub CPU, the ASCA-3 I/O board's H8 and the **AMC board's Fujitsu MB90611A** (the handlebar / motor board, without which the cabinet
takes no coin and no control) -- are translated to C, and the hardware around them is our own code. Nothing interprets ROM code; MAME was
used only as a reference (MAME itself cannot play this game: with the AMC board fitted it runs at well under 1 % speed).

**No game data is included.** You need your own copy of MAME's ROM set `motoxgo.zip` (Motocross Go!, World, MG3 Ver. A) and, for a split
set, the I/O board's device zip `namco_asca3a.zip` (asca-3a.ic14).

Ported to this fork from [spacestate1's namco22-decompile 0.11.0](https://github.com/spacestate1/namco22-decompile) (the lifted program,
the translated H8 and AMC programs, the AMC board model): the game runs on `../s23`, with the fork's display options (the 3D texture filters
-- bilinear, sharp bilinear, trilinear, sharp trilinear, anisotropic 2x-16x -- widescreen, motion smoothing) and fixes of its own:

- on the result screen the stadium and the sky fade; the rider, the bike and the mechanic stay solid, not see-through as in MAME
  (`alpha_entry`, src/mx_game.c -- as the arcade footage of a lost race shows); the attract's jet fly-over fades the sky and the
  desert evenly with the rest;
- widescreen: the Top 6 pages' checkered floor reaches the wide edges (one more ring of its tiles);
- **the attract's film plays** (black in MAME too). It is in the data ROM (0x08D00000-0x08FC5490: a table of 266 compressed frames), and
  the game decodes it into the text layer's character RAM, a slice at a time, "while the beam counter < 485", from just after vblank.
  The counter on this board is a plain line count that starts at vblank (as on Evolution 2), not MAME's `line * 2 | vblank`: there it
  read 960 already, nothing was decoded and the picture stayed empty (`beam_plain`). The masks with the MOTOCROSS GO! letters cut out
  are colour-mode-1 polygons that stay over the text layer (`cmode1_over_text`, MAME's rule for direct polygons). Found by watching
  500 GP in MAME, whose film is read from its data ROM into the same character RAM.
- with that counter the main loop waits for line 520 reading it back to back (~260000 reads a frame in the race: 50-56 fps on a PC
  with the CPU almost idle); those reads are fast-forwarded line by line (`beam_wait_*`, the same emulated time passes).

## Download

In this fork's releases, beside the other games (`MotocrossGo.exe` on Windows): put `motoxgo.zip` and `namco_asca3a.zip` in `roms`.

## Building from source (Linux)

```bash
./build.sh /path/to/motoxgo.zip /path/to/namco_asca3a.zip   # unpacks and checks the ROM, translates the two H8 programs and the AMC board's program, builds
./launch.sh                          # play (./launch.sh 2 = a 2x window, --fullscreen)
```
The game program is generated C (`gen/motoxgo_lifted_*.c`): allow about 1 GB of memory per parallel compile (`JOBS=2 ./build.sh ...`).
Windows: `./build-windows.sh` (MinGW-w64 cross compiler) after `./build.sh`.

## Controls

| | Keyboard | Pad |
|---|---|---|
| Coin (two a game) | `5` | Back |
| Start | `1`, `Enter` | Start |
| Bank (lean the bike) | `Left` / `Right`, `A` / `D` | the left stick left / right, LT / RT (how far you pull) |
| Steer (the handlebar) | `Up` / `Down` | the left stick up / down |
| Throttle | `X`, `Space` | A, RB |
| Brake | `Z`, `Left Shift` | B, LB |
| View | `V` | Y |
| Menu selection up / down | `W` / `S`, `PageUp` / `PageDown` | D-pad |
| Test switch / Service | `F2` / `9` | |
| Menu | `Esc` | R3 |

Every key and button can be changed in Esc > Controls. A steering wheel with pedals works too, and a wheel with force feedback gets the
handlebar motor the game drives (Esc > Controls > Force feedback; 0 % is off). Bank and Steering are two separate axes, as in MAME
(Bank = X, Steering = Y), and both reach the cabinet's whole range; `bike_lean` / `bike_steer` in `motoxgo.cfg` (percent, default
100) narrow them.

## What works

Power-on, the attract, coins, the course and bike menus, a whole race with the throttle, brake and leaning, the handlebar motor on a
force-feedback wheel, widescreen and the display options. The AMC board's translated program is checked instruction for instruction
against MAME's own interpreter over a whole session (`tools/amc_gate.sh`).

Not yet: the picture and sound are not compared against MAME yet; not tested on real Windows hardware or a real force-feedback wheel.
