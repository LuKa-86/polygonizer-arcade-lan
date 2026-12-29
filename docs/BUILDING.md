# Building Polygonizer

Players do not need any of this: the [releases](https://github.com/LuKa-86/polygonizer-arcade-lan/releases/latest) are ready to run.

## Building
<details>
<summary><b>Show how to build</b> (Windows with MSYS2, Linux)</summary>


On Windows, in an MSYS2 *MINGW64* shell with `mingw-w64-x86_64-toolchain`, `-cmake`, `-ninja`, `-pkgconf`, `-SDL2`,
`-zlib`, `-python` and `-python-numpy` installed. Each game's ROM files must be unpacked in its `extracted/` folder first:
its sound and DSP programs are translated from them at build time (see the original README).

```
cmake -S tokyowar -B tokyowar/build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DZLIB_LIBRARY=/mingw64/lib/libz.a
ninja -C tokyowar/build          # the same for every game folder (cybsled: -j1)
```

Game folders: `tokyowar raverace acedriver victlap cybrcomm adillor airco22 alpiner alpines alpinr2 aquajet cybrcycc
dirtdash timecris cybsled aking finfurl crszone gunwars panicprk downhill tc2 ridgerac`.

On Linux (any distribution: `./install-deps.sh` installs the compiler, CMake, SDL2, zlib and OpenGL headers), the games
with their own `build.sh` build in one step from the ROM zips, e.g. Rapid River and Gunmen Wars:

```
export N22TOOLS=~/n22tools       # Ghidra 12.1.4 (ghidra_12.1.4_PUBLIC/), an empty work/ folder; Java 21 from your distribution
rapidrvr/build.sh rapidrvr.zip namco_asca1.zip     # the first time: unpacks the ROMs, translates the program, builds
gunwars/build.sh gunwars.zip namco_asca5.zip       # or a clone: gunwarsj.zip / gunwarsa.zip with gunwars.zip
panicprk/build.sh panicprk.zip namco_asca3a.zip    # Panic Park
downhill/build.sh downhill.zip namco_asca3.zip     # Downhill Bikers (split sets: add downhillu.zip)
./launch.sh rapid                                  # or: ./launch.sh gunmen / panic   (a number for the window size, --fullscreen)
```

The launcher builds on Windows, Linux and macOS the same way: `cmake -S launcher -B launcher/build && cmake --build launcher/build`.
The release packages for Linux and macOS are built by `.github/workflows/release.yml` on GitHub's machines
(`tools/release/build_all.sh`, every build listed in `tools/release/builds.txt`, then `tools/make_arcade_kit.sh`); the
translated programs it needs are made on the Windows build PC by `tools/release/make_inputs.py` and are never in git.

The new 68020 ports are translated from each game's own program with Ghidra and this fork's translator
(`tools/gen/lift68k.py`, `tools/gen/ghidra/`); Gunmen Wars with its MIPS translator (`tools/gen/liftmips.py`,
`gunwars/tools/regen.sh`); their `tools/import.sh` / `regen.sh` need `N22TOOLS` set to the folder with Ghidra and a JDK.
The link tests run four copies on one PC over 127.0.0.1, with network faults injected:
`tokyowar/tools/link_tests.sh` and `raverace/tools/link_tests.sh` (`gather`, `missing`, `bad`, `skew`, `crash`).

</details>

## What's in this repository

<details>
<summary><b>Show the map of the folders</b></summary>

GitHub's file list shows, beside each folder, the last change made in it; this table says what each folder *is*.
Every game lives in its own folder named after its MAME set, with its own build (`CMakeLists.txt`), its own code
(`src/`) and the translated arcade program (`gen/`, made from your ROMs at build time and never stored here).

| Folder | What it is |
|---|---|
| `launcher/` | The launcher, `Polygonizer`: the game list, ways to play, settings, starting at power-on |
| `engine/` | The shared Super System 22 engine: graphics, sound chips, input, menus, the cabinet link |
| `s23/` | The shared System 23 engine (Time Crisis II and the System 23 / Super System 23 games) |
| `src/`, `include/`, `CMakeLists.txt` | **Prop Cycle**, the original project's first game, kept at the top as it always was |
| `aircomb/` `cybsled/` `driveyes/` `solvalou/` `starblad/` `winrun/` | System 21: Air Combat, Cyber Sled, Driver's Eyes, Solvalou, Starblade, Winning Run (all three versions) |
| `ridgerac/` `ridgera2/` `raverace/` `acedriver/` `victlap/` `cybrcomm/` `cybrcycc/` | System 22: Ridge Racer, Ridge Racer 2, Rave Racer, Ace Driver, Victory Lap, Cyber Commando, Cyber Cycles |
| `tokyowar/` `alpiner/` `alpinr2/` `alpines/` `aquajet/` `airco22/` `adillor/` `dirtdash/` `timecris/` | Super System 22: Tokyo Wars, Alpine Racer, Alpine Racer 2, Alpine Surfer, Aqua Jet, Air Combat 22, Armadillo Racing, Dirt Dash, Time Crisis |
| `finfurl/` `rapidrvr/` | Gorgon: Final Furlong, Rapid River |
| `tc2/` `crszone/` `gunwars/` `motoxgo/` `panicprk/` `downhill/` | System 23: Time Crisis II, Crisis Zone, Gunmen Wars, Motocross Go!, Panic Park, Downhill Bikers |
| `500gp/` `aking/` `raceon/` `finfurl2/` | Super System 23: 500 GP, Angler King, Race On!, Final Furlong 2 |
| `tools/` | The translators that turn the arcade programs into C (`tools/gen/`), the package maker, release scripts |
| `packaging/` | What goes in the download: the READ MEs, firewall helper, LAN test, Linux desktop files |
| `docs/` | The [player's guide](GUIDE.md), link details, ROM lists, pictures for this page |
| `server/` | The original project's online-play server (not needed for cabinets or LAN play) |
| `third_party/` | Nuklear, the small library that draws the menus, and the Recomp Achievements library |
| `build.sh`, `build-windows.sh`, `install-deps.sh`, `launch.sh` | The original project's build and start scripts for Prop Cycle |

</details>

## Making a package and setting up cabinets

1. Build the games and the launcher (above), then put the package together:
   `tools/make_arcade_kit.sh <package folder> <folder with your MAME zips>`. Each game's zips go into its own `roms`
   folder, and each game unpacks them on its first start.
2. Copy the package folder to every cabinet PC.
3. On every PC, start the game with **Full screen** under **Link** in the launcher. Press
   **Esc**, open **Network**, give each PC its own **This cabinet** number and set **Cabinets in set**. The cabinets
   find each other by themselves; **Find cabinets** lists them. Time Crisis II: cabinet 1 = left side, 2 = right.
4. Close the game on every PC and start them all again. They wait up to a minute for each other, then link.
5. In the launcher's Settings, choose the game for *Start a game when Windows starts*.

The package's `READ ME.txt` walks through all of it, and its `LAN test` folder checks a set of PCs;
[docs/ARCADE_LAN.md](ARCADE_LAN.md) describes the link in more detail.
