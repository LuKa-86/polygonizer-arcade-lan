<p align="center">
  <img src="docs/images/header.jpg" alt="Polygonizer: Namco's 1990s 3D arcade games, native on a PC" width="100%">
</p>

<p align="center">
  <b>Polygonizer brings the work of several projects together in one place:</b> spacestate1's rebuilt games, the
  ports from this project and from PantaRei1983's fork, all behind one launcher, plus linked cabinets, widescreen,
  texture filters and cabinet extras. It is built to put a modern PC in place of a failing board inside a real cabinet,
  with linked cabinets racing and fighting each other over a network the way the original boards did over their
  link cable.
</p>

<p align="center">
  <a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/games-37-e4002b?style=for-the-badge" alt="37 games">
  <img src="https://img.shields.io/badge/runs_on-Windows%20%C2%B7%20Linux-6e7681?style=for-the-badge" alt="Runs on Windows, Linux">
  <img src="https://img.shields.io/badge/boards-System%2021%20%C2%B7%2022%20%C2%B7%20Super%2022%20%C2%B7%20Gorgon%20%C2%B7%2023-1f6feb?style=for-the-badge" alt="Boards: System 21, 22, Super 22, Gorgon, 23">
  <img src="https://img.shields.io/badge/cabinet%20link-over%20LAN-f2a900?style=for-the-badge" alt="Cabinet link over LAN">
  <img src="https://img.shields.io/badge/licence-MIT-2ea043?style=for-the-badge" alt="MIT licence">
</p>

<p align="center">
  <a href="#download"><b>Download</b></a> &nbsp;·&nbsp;
  <a href="docs/GUIDE.md"><b>Player's guide</b></a> &nbsp;·&nbsp;
  <a href="#the-games">The games</a> &nbsp;·&nbsp;
  <a href="#setting-up">Setting up</a> &nbsp;·&nbsp;
  <a href="#the-cabinet-link-all-new-in-this-fork">Cabinet link</a> &nbsp;·&nbsp;
  <a href="#version-history">Version history</a> &nbsp;·&nbsp;
  <a href="#building">Building</a>
</p>

> *Named after "Polygonizer", Namco's own name for System 21, its first 3D polygon board. Every game here comes from
> that line of boards: System 21, 22, Super 22, Gorgon and System 23.*

**An unofficial fan project, not affiliated with Bandai Namco.** **You need your own copy of the games:** this
repository contains no ROMs or game data.

<table>
  <tr>
    <td align="center"><img src="docs/images/gallery/tokyowar.jpg" alt="Tokyo Wars"><br><sub><b>Tokyo Wars</b> · 4 linked</sub></td>
    <td align="center"><img src="docs/images/gallery/raverace.jpg" alt="Rave Racer"><br><sub><b>Rave Racer</b> · 4 linked</sub></td>
    <td align="center"><img src="docs/images/gallery/ridgerac.jpg" alt="Ridge Racer"><br><sub><b>Ridge Racer</b></sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/gallery/solvalou.jpg" alt="Solvalou"><br><sub><b>Solvalou</b> · overhead panel</sub></td>
    <td align="center"><img src="docs/images/gallery/starblad.jpg" alt="Starblade"><br><sub><b>Starblade</b> · cabinet lamps</sub></td>
    <td align="center"><img src="docs/images/gallery/aircomb.jpg" alt="Air Combat"><br><sub><b>Air Combat</b> · System 21</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/gallery/driveyes.jpg" alt="Driver's Eyes"><br><sub><b>Driver's Eyes</b> · three screens</sub></td>
    <td align="center"><img src="docs/images/gallery/crszone.jpg" alt="Crisis Zone"><br><sub><b>Crisis Zone</b> · widescreen</sub></td>
    <td align="center"><img src="docs/images/gallery/timecrs2.jpg" alt="Time Crisis II"><br><sub><b>Time Crisis II</b> · twin cabinet</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/gallery/propcycl.jpg" alt="Prop Cycle"><br><sub><b>Prop Cycle</b></sub></td>
    <td align="center"><img src="docs/images/gallery/alpinr2.jpg" alt="Alpine Racer 2"><br><sub><b>Alpine Racer 2</b> · 2 linked</sub></td>
    <td align="center"><img src="docs/images/gallery/finfurl.jpg" alt="Final Furlong"><br><sub><b>Final Furlong</b> · 4 linked</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/gallery/gunwars.jpg" alt="Gunmen Wars"><br><sub><b>Gunmen Wars</b> · 3 linked</sub></td>
    <td align="center"><img src="docs/images/gallery/panicprk.jpg" alt="Panic Park"><br><sub><b>Panic Park</b></sub></td>
    <td align="center"><img src="docs/images/gallery/aking.jpg" alt="Angler King"><br><sub><b>Angler King</b> · English captions</sub></td>
  </tr>
</table>

## Download

**[Get the latest release](https://github.com/LuKa-86/polygonizer-arcade-lan/releases/latest)**: one package per system,
each with the launcher and every game.

| System | Package | Notes |
|---|---|---|
| **Windows** 10 / 11, 64-bit | `Polygonizer-<version>-windows-x64.zip` | The tested one: what runs in the cabinets |
| **Linux**, 64-bit PC | `Polygonizer-<version>-linux-x86_64.tar.gz` | Needs SDL2 and OpenGL (`sudo apt install libsdl2-2.0-0 libopengl0`) |

Unpack it, put each game's MAME ROM zips in `games/<Game>/roms` (the package's `READ ME.txt` lists them), and start
`Polygonizer`. The Linux package is built on GitHub's own build machines and has not yet been played on
real Linux hardware: reports are welcome on the [issues page](https://github.com/LuKa-86/polygonizer-arcade-lan/issues).

**New to it? Read the [player's guide](docs/GUIDE.md)**: the launcher and its settings, party modes (2 or 4 players
on one PC), linking cabinets, every page of the in-game menu, and what to do when something goes wrong.

## Highlights

- **37 games on one launcher**, from 1988's Winning Run to 1999's Crisis Zone. Pick a game and the way to play it
  (one cabinet, linked cabinets, a window, three screens), and the cabinet can start straight into it at power-on.
- **Cabinet link over a network**: up to 4 cabinets race or fight together, each one a PC, the way the original boards
  linked by cable. Tested across real PCs, not just on one machine.
- **Made for real cabinets**: the cabinets' own controls (wheels, guns, levers, flight sticks), lamps, vibration,
  Solvalou's overhead panel and light bar, Driver's Eyes on three monitors.
- **Better than the board, if you want it**: widescreen, texture filtering (bilinear to anisotropic 16x), CRT and
  curved-screen effects. Every addition has an off switch, and the original look is always one setting away.
- **Native code, not emulation**: each game's program is translated to C from your own ROMs, so it runs at full
  speed on ordinary hardware.

## Where it comes from

**A fork of [namco22-decompile](https://github.com/spacestate1/namco22-decompile) by
[spacestate1](https://github.com/spacestate1).** namco22-decompile rebuilds Namco's 1990s 3D arcade games so they run
natively on a PC, and all of that groundwork is spacestate1's. Huge respect and thanks: please star and support
[the original project](https://github.com/spacestate1/namco22-decompile), and use it for playing at home or online.

- **This project** began as a LAN fork of namco22-decompile, made to link real cabinets: a PC in place of the boards,
  linked cabinets over a wired network, and the cabinet starting by itself at power-on. That was the start; it has
  since grown into Polygonizer, which gathers every game into one launcher and adds the System 21 games (Starblade, Solvalou, Air Combat,
  Driver's Eyes, the three Winning Runs), the Gorgon games (Rapid River, Final Furlong), Gunmen Wars, every Super System
  22 game (Air Combat 22, Alpine Racer, Alpine Racer 2, Alpine Surfer, Aqua Jet, Cyber Cycles) and Ace Driver: Victory
  Lap.
- **[PantaRei1983's fork](https://github.com/PantaRei1983)**, merged in, adds Ridge Racer,
  Panic Park, Downhill Bikers and 500 GP, the texture filters, and a set of game fixes (Prop Cycle's full attract mode
  and working replays among them).

## Why this exists

The original boards in these cabinets are 25 to 30 years old. They fail, spares are scarce, and a linked set is only
as good as its weakest board. The project started as a way to **restore a 4-player linked Tokyo Wars set-up**, and has
grown into a way to **keep other Namco machines of that era running** with a modern PC in each cabinet.

> **Project status:** a hobby project, with no regular updates or support.
> Bug reports and pull requests are welcome but may not get picked up. You are welcome to fork it under the same licence
> (MIT).

<p align="center">
  <img src="docs/images/launcher.png" alt="The launcher: the games, and the ways to play the chosen one" width="85%">
  <br><sub>The launcher: every game, and the ways to play the one you pick.</sub>
</p>

## The games

Every game is grouped by its board, oldest board first, then sorted by name.

<p>
  <img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"> ported in Polygonizer &nbsp; <img src="https://img.shields.io/badge/PantaRei1983-8957e5?style=flat-square" alt="From PantaRei1983's fork"> from <a href="https://github.com/PantaRei1983">PantaRei1983's fork</a>, merged in &nbsp; <img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"> from spacestate1's original project
  <br><img src="https://img.shields.io/badge/link-up_to_4-1f6feb?style=flat-square" alt="Link: up to 4"> cabinets on the network play together, as the original boards did over their link cable
</p>

<table>
  <tr><th align="left">Game</th><th>Year</th><th align="left">Play</th><th align="left">From</th><th align="left">Notes</th></tr>
  <tr><th colspan="5" align="left"><br>System 21 <sub>· Namco's first polygon board, 1988 to 1993 · 8 games</sub></th></tr>
  <tr><td><b>Air Combat</b></td><td>1992</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>Jet-fighter missions: the first Air Combat, before Air Combat 22</td></tr>
  <tr><td><b>Cyber Sled</b></td><td>1993</td><td><img src="https://img.shields.io/badge/link-2-1f6feb?style=flat-square" alt="Link: 2"></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>Hover-tank duels; extra here: the cabinet link (the original project links only online) and party mode for 2</td></tr>
  <tr><td><b>Driver's Eyes</b></td><td>1990</td><td><sub>1 cabinet, 3 screens</sub></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>Formula racing across three monitors, all from one PC</td></tr>
  <tr><td><b>Solvalou</b></td><td>1991</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>Xevious in 3D, with the deluxe cabinet's overhead panel and light bar</td></tr>
  <tr><td><b>Starblade</b></td><td>1991</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>Space-battle gun game. Extra here: the cabinet's lamps and vibration, the CRT-and-mirror screen filter, glass glare and screen shape</td></tr>
  <tr><td><b>Winning Run</b></td><td>1988</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>Namco's first polygon racer</td></tr>
  <tr><td><b>Winning Run '91</b></td><td>1991</td><td><img src="https://img.shields.io/badge/link-up_to_4-1f6feb?style=flat-square" alt="Link: up to 4"></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>Formula racing: the last of the Winning Run series</td></tr>
  <tr><td><b>Winning Run Suzuka Grand Prix</b></td><td>1989</td><td><img src="https://img.shields.io/badge/link-up_to_4-1f6feb?style=flat-square" alt="Link: up to 4"></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>Formula racing at Suzuka</td></tr>
  <tr><th colspan="5" align="left"><br>System 22 <sub>· 1993 to 1996 · 7 games</sub></th></tr>
  <tr><td><b>Ace Driver</b></td><td>1994</td><td><img src="https://img.shields.io/badge/link-up_to_4-1f6feb?style=flat-square" alt="Link: up to 4"></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>Formula racing; extra here: the cabinet link and party mode for up to 4 (8 cabinets is experimental)</td></tr>
  <tr><td><b>Ace Driver: Victory Lap</b></td><td>1996</td><td><img src="https://img.shields.io/badge/link-up_to_4-1f6feb?style=flat-square" alt="Link: up to 4"></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>Ace Driver's sequel, with party mode for up to 4 (8 cabinets is in the code but not yet reliable)</td></tr>
  <tr><td><b>Cyber Commando</b></td><td>1994</td><td><img src="https://img.shields.io/badge/link-2-1f6feb?style=flat-square" alt="Link: 2"></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>Robot battles in 3D arenas; extra here: the cabinet link and party mode for 2</td></tr>
  <tr><td><b>Cyber Cycles</b></td><td>1995</td><td><img src="https://img.shields.io/badge/link-up_to_4-1f6feb?style=flat-square" alt="Link: up to 4"></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>Motorbike racing, with party mode for up to 4</td></tr>
  <tr><td><b>Rave Racer</b></td><td>1995</td><td><img src="https://img.shields.io/badge/link-up_to_4-1f6feb?style=flat-square" alt="Link: up to 4"></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>Ridge Racer's successor, with party mode for up to 4</td></tr>
  <tr><td><b>Ridge Racer</b></td><td>1993</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/PantaRei1983-8957e5?style=flat-square" alt="From PantaRei1983's fork"></td><td>The first Ridge Racer</td></tr>
  <tr><td><b>Ridge Racer 2</b></td><td>1994</td><td><img src="https://img.shields.io/badge/link-up_to_4-1f6feb?style=flat-square" alt="Link: up to 4"></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>Ridge Racer for linked cabinets; extra here: two more camera views and party mode for up to 4</td></tr>
  <tr><th colspan="5" align="left"><br>Super System 22 <sub>· 1995 to 1997 · 10 games</sub></th></tr>
  <tr><td><b>Air Combat 22</b></td><td>1995</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>Jet-fighter missions; this package uses its own port</td></tr>
  <tr><td><b>Alpine Racer</b></td><td>1995</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>Skiing; builds from any of MAME's sets</td></tr>
  <tr><td><b>Alpine Racer 2</b></td><td>1996</td><td><img src="https://img.shields.io/badge/link-2-1f6feb?style=flat-square" alt="Link: 2"></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>Skiing, head to head on 2 linked cabinets, with party mode for 2</td></tr>
  <tr><td><b>Alpine Surfer</b></td><td>1996</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>Snowboarding</td></tr>
  <tr><td><b>Aqua Jet</b></td><td>1996</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>Jet-ski racing</td></tr>
  <tr><td><b>Armadillo Racing</b></td><td>1997</td><td><img src="https://img.shields.io/badge/link-up_to_4-1f6feb?style=flat-square" alt="Link: up to 4"></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>Trackball racing as an armadillo; extra here: the cabinet link and party mode for up to 4</td></tr>
  <tr><td><b>Dirt Dash</b></td><td>1995</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>Off-road racing</td></tr>
  <tr><td><b>Prop Cycle</b></td><td>1996</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>Pedal-powered flight; full attract mode and working replays</td></tr>
  <tr><td><b>Time Crisis</b></td><td>1995</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>The first Time Crisis: light-gun shooting, with the pedal to take cover</td></tr>
  <tr><td><b>Tokyo Wars</b></td><td>1996</td><td><img src="https://img.shields.io/badge/link-up_to_4-1f6feb?style=flat-square" alt="Link: up to 4"></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>Team tank battles, with party mode for up to 4; where this project started</td></tr>
  <tr><th colspan="5" align="left"><br>Gorgon <sub>· the early System 23 family, 1997 · 2 games</sub></th></tr>
  <tr><td><b>Final Furlong</b></td><td>1997</td><td><img src="https://img.shields.io/badge/link-up_to_4-1f6feb?style=flat-square" alt="Link: up to 4"></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>Horse racing on a rocking horse</td></tr>
  <tr><td><b>Final Furlong 2</b></td><td>1998</td><td><img src="https://img.shields.io/badge/link-up_to_4-1f6feb?style=flat-square" alt="Link: up to 4"></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>Horse racing on a rocking saddle (Super System 23 + GMEN), a Gallop button for keyboard and pad</td></tr>
  <tr><td><b>Rapid River</b></td><td>1997</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>White-water rafting</td></tr>
  <tr><th colspan="5" align="left"><br>System 23 <sub>· 1997 to 1999 · 6 games</sub></th></tr>
  <tr><td><b>Crisis Zone</b></td><td>1999</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>Light-gun shooter; widescreen and graphics fixes</td></tr>
  <tr><td><b>Downhill Bikers</b></td><td>1997</td><td><img src="https://img.shields.io/badge/link-up_to_4-1f6feb?style=flat-square" alt="Link: up to 4"></td><td><img src="https://img.shields.io/badge/PantaRei1983-8957e5?style=flat-square" alt="From PantaRei1983's fork"></td><td>Mountain-bike racing, with party mode for up to 4</td></tr>
  <tr><td><b>Gunmen Wars</b></td><td>1998</td><td><img src="https://img.shields.io/badge/link-up_to_3-1f6feb?style=flat-square" alt="Link: up to 3"></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>Team shoot-outs (System 23 + GMEN), NamCam photo from a webcam, party mode for 2; 4 cabinets is experimental</td></tr>
  <tr><td><b>Motocross Go!</b></td><td>1997</td><td><img src="https://img.shields.io/badge/link-up_to_4-1f6feb?style=flat-square" alt="Link: up to 4"></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>Motocross racing on three courses with two bikes, with party mode for up to 4</td></tr>
  <tr><td><b>Panic Park</b></td><td>1998</td><td><sub>1 cabinet, 2 players</sub></td><td><img src="https://img.shields.io/badge/PantaRei1983-8957e5?style=flat-square" alt="From PantaRei1983's fork"></td><td>Party mini-games for 2 players on one cabinet</td></tr>
  <tr><td><b>Time Crisis II</b></td><td>1997</td><td><img src="https://img.shields.io/badge/link-twin_cabinet-1f6feb?style=flat-square" alt="Link: twin cabinet"></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>Light-gun shooter: the left and right sides linked for two players, with party mode for 2</td></tr>
  <tr><th colspan="5" align="left"><br>Super System 23 <sub>· 1998 · 3 games</sub></th></tr>
  <tr><td><b>500 GP</b></td><td>1998</td><td><img src="https://img.shields.io/badge/link-up_to_4-1f6feb?style=flat-square" alt="Link: up to 4"></td><td><img src="https://img.shields.io/badge/PantaRei1983-8957e5?style=flat-square" alt="From PantaRei1983's fork"></td><td>Motorbike Grand Prix racing, with party mode for up to 4</td></tr>
  <tr><td><b>Angler King</b></td><td>1998</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>Sea fishing with rod and reel; captions redrawn in English in the game's own style</td></tr>
  <tr><td><b>Race On!</b></td><td>1998</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>Bumper-car racing (Super System 23 + GMEN), NamCam photo from a webcam or a photo file (Windows)</td></tr>
</table>

Every linked game has been tested linking several copies on one PC. Tokyo Wars, Rave Racer, Cyber Cycles,
Time Crisis II and Gunmen Wars have also been tested linking across three real PCs.

## Fixes and improvements over the original project

### The cabinet link (all new in this fork)

<details>
<summary><b>Show the cabinet link features</b> (12 games, finds the other cabinets by itself, link lights, LAN test kit)</summary>

- **A local-network link** for 12 games, modelled on Namco's own link chips (the C139 on System 21/22, the C422 on
  System 23 and on Final Furlong's Gorgon board, where it makes a ring of up to 4 cabinets, the GMEN board's FireWire
  link for Gunmen Wars). The games run their original link code unchanged.
- **Links at power-on, like the boards.** Cabinets wait up to a minute for each other, then start together. A cabinet
  that starts late or restarts plays alone until the set is restarted, as on the real hardware.
- **Finds the other cabinets by itself.** *Find cabinets* on the Network page fills in every PC's address, and the
  Network page is the same in every linked game.
- **Works without a router.** PCs wired to a plain switch use Windows' automatic addresses (169.254.x.x) and still link.
- **Copes with PCs that have several network connections** (Wi-Fi, VPNs such as Tailscale, virtual adapters): replies go
  back out of the connection the other cabinet was heard on, so a VPN can't steal the link.
- **Safety net:** if its partners disappear, a cabinet shows *LINK LOST - RESTARTING* and starts again, alone, instead
  of being stuck in a battle nobody else is in.
- **Link lights:** small status lights in a corner of the screen, one per cabinet, for setting up.
- **Several copies on one PC** pace themselves by timer, so background windows don't lag (for testing and party mode).
- **LAN test kit:** three .bat files that run a test on every PC, collect the logs on one PC and print a plain report
  (linked or not, one-way links, lost links, link quality, a PC running too slow).

</details>

<p align="center">
  <img src="docs/images/tokyowar-link-4cab.jpg" alt="Tokyo Wars: the four cabinets' screens during one linked battle" width="80%">
</p>

### Running in a cabinet

<details>
<summary><b>Show what makes it cabinet-ready</b> (launcher, start at power-on, arcade mode, party modes)</summary>

- **A full-screen launcher** (`Polygonizer.exe`) for every game, driven by keyboard, controller or mouse.
- **Link play only when you ask for it**: **Full screen** and **Window** always play on their own. A game's **Link**
  buttons look for the other cabinets first (Start or S skips the wait). The launcher sets each game's own Link play
  setting to match whenever it starts one. Closing one window of a Test or Party set closes them all.
- **Starts a game when Windows starts**, and **starts it again if it ever closes**, so the cabinet always comes back to
  its attract mode.
- **Arcade mode:** the original project's online pages are hidden. Coins and Start work as on the original machines;
  each game's test-menu settings (cabinet ID, team colour and so on) are kept per cabinet.
- **Esc only opens and closes the menu** (the original's double-Esc quits, which a cabinet does not want).
- **Session recordings** (off by default; launcher Settings): each game keeps the last session's inputs, so a problem can be replayed exactly. **F9** saves a
  picture and a replayable capture of a glitch. A crash keeps its log (and its recording, when recordings are on).
- **Party modes:** 2 or 4 players on one PC, split screen, a controller each.

</details>

### Game fixes

<details>
<summary><b>Show the game fixes</b> (Victory Lap, Air Combat 22, Crisis Zone, Gunmen Wars, Angler King, engines)</summary>

- **Victory Lap:** collision tables and race crashes fixed; test mode works; the rev needle is no longer dimmed.
- **Air Combat 22:** crashes in attract, at mission end and after the mission 2 refuel fixed; stuck sprites fixed; pitch
  and throttle can be rebound; the gunsight's pitch ladder no longer cuts thin lines through the TIME LIMIT / SCORE text
  in the second attract demo (the polygon-over-text mask now stays inside each polygon's clip window).
- **Crisis Zone:** widescreen HUD with the score bars at the screen edges; 4:3 with fading bars outside play; tank
  shadow colours fixed; HUD icons drawn over the bars; zone-select ticker scrolls on its own.
- **Gunmen Wars:** the namco logo matched to real-cabinet footage; widescreen HUD; NamCam from a webcam or a picture.
- **Angler King:** better english subtitles implementation.
- **System 23 engine:** about 4 times faster priority drawing; correct texture sampling for some polygons.
- **Super 22 / System 22:** translucent sprites over text; priority of some polygons over the text layer; guard-band
  polygons drawn.
- **Menus:** quick clicks and touchpad taps are no longer lost; a controller's D-pad moves one row, not two.

</details>

### New games, texture filters and fixes from PantaRei1983's fork

<details>
<summary><b>Ridge Racer</b>: new port, fully playable</summary>

- **Ridge Racer (new port, System 22) -- fully playable:** MAME's `ridgerac` set (World, RR2 Ver.B), on the Ridge Racer 2 / Rave Racer runtime, with the
  master DSP and sound MCU interpreted (as Victory Lap). Two fixes it needed, shared by every 68020 port:
  - The translator (`tools/gen/lift68k.py`) rewrites `cmp2` / `chk2`: Ghidra reads the bounds through a pointer it loads from
    the effective address (they are AT it), compares the whole data register, and reads a PC-relative pair 2 bytes early.
    Ridge Racer's course culling uses it, and drew no road or ground until it was fixed. Re-run a game's `tools/regen.sh`
    to get the fix in its translation.
  - The translator also keeps the 68000's X flag: CMP / CMPI / CMPA / CMPM leave it alone and ADDX sets it (Ghidra does the
    opposite). Ridge Racer's BCD lap time gained a minute at every lap -- the same bug Ridge Racer 2's first translation had
    (fixed there after the fact).
  - `abcd` / `sbcd` in their memory form (`-(Ay),-(Ax)`) are decimal too: Ghidra's p-code left them binary, so Ridge
    Racer's gold TIME countdown went 50 -> 4F -> 4E ... and drew the wrong digit tiles. Now 50 -> 49.
  - Vertex lighting (point ROM packet 0x10) follows MAME's current `namcos22_v.cpp` (after 0.289): flat or Gouraud, the mesh
    width, triangles and the packet's own intensity, the normal index advancing once per quad. The waving flag in the
    attract mode and the rotating sign before the second tunnel are smoothly lit; the same code draws Prop Cycle's
    score / time, Time Crisis' knives and Armadillo Racing's title logo.
  - Build: `ridgerac/build.sh ridgerac.zip namcoc74.zip` (unpacks the ROMs), then `ridgerac/tools/import.sh` once with
    `N22TOOLS` set (Ghidra translates the program), then `ridgerac/build.sh` again. Start it with `./launch.sh rr1`.
  <p align="center">  
  <img width="80%" alt="Ridge Racer Flag Title" src="docs/images/ridgeracer-arcade-flag-title-widescreen.png" />
  <img width="80%" alt="Ridge Racer Start" src="docs/images/ridgeracer-start-race-widescreen.png" />
  <img width="80%" alt="Ridge Racer Ingame" src="docs/images/ridgeracer-ingame-race-widescreen.png" />
  </p>

</details>
<details>
<summary><b>Panic Park</b>: new port, fully playable</summary>

- **Panic Park (new port, System 23) -- fully playable:** every mini-game runs to the end with the arcade's picture and sound;
  only a few very minor graphics glitches remain. In widescreen, UFO Panic's night sky (a flat picture painted for 4:3)
  is stretched to fill the wide screen instead of leaving black bars at the sides, and the stone frame of the Panic King
  attract screens is widened to the full screen width (both only in widescreen; 4:3 is unchanged). The HUD (score / lives cans, timers), the Panic King
  intro's START button and the PANIC PARK plate are drawn over the scene, as on the arcade (a priority the game sets per
  viewport, unknown to MAME). **Before the first game, calibrate both players' levers:** press F2 to enter
  the service mode and run the lever calibration there (uncalibrated, the centred lever puts the character off to one side).
  Decompiled from MAME's `panicprk` set (World, PNP2 Ver. A, with the ASCA-3A I/O board in
  `namco_asca3a.zip`) the same way as Rapid River: `panicprk/build.sh panicprk.zip namco_asca3a.zip` translates the program
  from your ROM with Ghidra (`N22TOOLS`) and builds it, `./launch.sh panic` starts it. Two players: the joystick on Left / Right
  (player 2 on A / D), START on 1 / 2, coin on 5; pads work (a second pad is player 2). No light gun, so no crosshair options.
  The lever is analogue: a pad's stick gives every position, a key moves it steadily and lets it come back to the centre.
  Fixed against the arcade footage and the TeknoParrot longplay: the C435 interrupt is now taken at once, as on the board
  (its handler sends the next part of the frame's state, which came late every few frames: heavy polygon flicker after the
  coins / START); the C435's state 9 (unknown to MAME) read as a signed depth offset for its part of the list (the practice's
  castle gate, the title's big PANIC PARK letters over the island, the Panic King's scores in their cans); Display > Depth
  "exact" is not offered here (it undid the game's own order); the red namco logo; the monitor's RULE and NEEDED
  pictures (an unnormalised clip window that overflowed MAME's viewport); the PANIC PARK plate swinging in over the monitor;
  exact depth inside a model (the close-ups).
  <p align="center">  
  <img width="80%" alt="Panic Park Title" src="docs/images/panicpark_title.png" />
  <img width="80%" alt="Panic Park Attract Mode" src="docs/images/panicpark_attractmode_widescreen.png" />
  <img width="80%" alt="Enter to Panic Park" src="docs/images/panicpark_enter_to_panic_park_widescreen.png" />
  <img width="80%" alt="Balloon Panic Stage" src="docs/images/panicpark_balloon_panic_stage_widescreen.png" />
  <img width="80%" alt="Ring Panic Stage" src="docs/images/panicpark_ring_panic_stage_widescreen.png" />
  </p>

</details>
<details>
<summary><b>Downhill Bikers</b>: new port, fully playable</summary>

- **Downhill Bikers (new port, System 23) -- fully playable:** boots, runs the whole attract mode (title, How to
  Play, the Course Preview with its full HUD and messages, the rankings) and a race from coin to finish, with the in-race HUD
  (rest time, position, speed, the course bar, the section messages). Decompiled from MAME's `downhillu` set (US, DH3 Ver. A
  -- the one MAME runs; it needs its parent `downhill.zip`) with the ASCA-3 I/O board in `namco_asca3.zip`:
  `downhill/build.sh downhill.zip namco_asca3.zip` (a merged `downhill.zip` holds downhillu's chips; with split sets add
  `downhillu.zip` to the command; `N22TOOLS` set, as for Panic Park), then `./launch.sh downhill`.
  Controls: Left / Right = handlebar, Up (or W) = pedal, Z / X = left / right brake (Down: both), 1 / Enter = START (the
  confirm button), 5 = coin, PgUp / PgDn / Home = the service Select up / down / Enter, F2 = test mode, 9 = service coin.
  Pads: left stick = handlebar, right trigger (or A) = pedal, LB / RB = brakes (left trigger: both), Start = START. The
  default coin setting is 4 coins a credit (change it in the test menu's COIN OPTIONS).
  Fixed on the way: switch tables Ghidra missed (a crash at the first course preview), the C417 point-ROM read port (the game
  reads its model directory through it: every model was wrong), the C435 model blend factor is signed (the dust puffs were
  screen-high slabs), the HUD glyph upload's time budget (the course preview had no text), the pedals (the encoder is read
  as the counts since the last read: the speed used to flip to full reverse every second), the handlebar centre of a new
  backup RAM (the bar at rest read as full lock), the riders in front of their cards before the race, the start fly-over
  down to the bottom of the screen, the rider's bio (the left half the board keeps from earlier frames), the sky dome's
  bright rim (a vertex shade above 1.0), a pad stick pushed fully left (it steered right), the CONTROLS pages' race clip (it was hidden under the frame of the
  mannequin's view). Display > Depth is not offered (it changed nothing here).
  In widescreen the attract pages' backdrops and frames, the ranking page, the race HUD bar with the strip over it and the
  black lines of HOW TO RIDE continue into the sides (copies of their own repeating edge; the tread bars, the warning and
  GAME OVER pages and the Results page stay 4:3; 4:3 untouched).
  The race messages ("ready", "set", "go!") and the ranking initials are drawn in one colour as on the arcade (their texture
  comes out as noise here); the title logo and the full-screen pictures (Powered by, the warning, GAME OVER, HOW TO RIDE) have no
  stray border lines any more. Known: the name entry after a win was not
  checked in widescreen.
  <p align="center">  
  <img width="80%" alt="Downhill Bikers Title" src="docs/images/downhill_title.png" />
  <img width="80%" alt="Downhill Bikers Ingame" src="docs/images/downhill_ingame.png" />
  </p>

</details>
<details>
<summary><b>3D texture filter</b>: bilinear, trilinear and anisotropic filtering</summary>

- **3D texture filter (Display > 3D texture filter)** for every textured game: **Off, Bilinear, Sharp bilinear, Trilinear,
  Sharp trilinear**, with **anisotropic filtering 2x / 4x / 8x / 16x** in the trilinear modes. Only the 3D polygons are
  filtered: the HUD, the text layer and the 2D sprites stay sharp. It replaces the Texture smoothing switch: Alpine
  Racer 2 and Alpine Surfer still start with Bilinear, and an older `texture_smoothing` line in a game's cfg is still read.
  - Super 22 / System 22 and Prop Cycle: atlas pages with mip levels; the sharp modes run in a small fragment shader.
    Config: `texture_filter` = `off | bilinear | sharp | trilinear | sharp-trilinear`, `texture_aniso`. Environment:
    `ENG_TEX_FILTER` = 0..4, `ENG_TEX_ANISO`. Fixed: with the trilinear filter, textures that were already sharp
    (Rave Racer's City skyscrapers, above all) could flash very blurry for a frame when the texture memory filled up. The
    textures on screen are now kept, and a texture already in memory is always found again.
  - System 23 / Gorgon (Time Crisis II, Crisis Zone, Angler King, Gunmen Wars, Panic Park, Rapid River, Final Furlong): filtered per fragment in the polygon
    shader, kept inside each polygon's own texels; never Gunmen Wars' photo page. Immediate polygons are filtered when they are 3D
    (corners at different depths: Final Furlong's horses and saddle-cloth numbers); flat screen panels stay sharp. Environment: `S23_TEX_FILTER`,
    `S23_TEX_ANISO`.
  - Rave Racer has its own Display rows for the same filters. Cyber Sled has no textures, so no filter rows.

</details>
<details>
<summary><b>Effects</b>: smoothing for 2D effect sprites</summary>

- **Effects (Display > Effects):** smoothing for the 2D effect sprites of Air Combat 22 (smoke and explosions), Cyber Commando
  (smoke and explosions), Dirt Dash (dust, mud, spray and a softer headlight glow on the car select screen), Prop Cycle, Time Crisis,
  Tokyo Wars (smoke, fire, sparks), Armadillo Racing (dust), Alpine Racer 2 (the snow spray, ice chips and clumps of earth
  thrown up by the skis) and Aqua Jet (the spray thrown over the screen's edges while riding, and the wall of water under the waterfall).
  - Effects are matched by the tile a sprite actually draws. Alpine Racer 2 draws its spray as linked sprites (tile 0
    plus a word from the link table), so the base tile alone would not tell them apart. `ENG_SPRLOG=-1` lists every
    sprite of every update, with both numbers.
  - Cyber Commando (System 22): a Display > Effects row smooths the explosions, which on System 22 are textured polygons (texture bank 5,
  u 0..511, v 1024..1535; `fx_tex` in the game table).
  - Rapid River (Gorgon): the water spray and foam sprites. With the option on, each sprite tile is drawn as a filtered
    quad at the output resolution, with no seams between tiles, instead of being stretched with nearest-neighbour
    sampling. Other sprites (HUD, title, text) stay sharp. Config: `effects_filter` = `off | on`. Environment:
    `S23_FX_FILTER` = 0 | 1.
  <p align="center">  
  <img width="80%" alt="Rapid River with no filter (Original Arcade)" src="docs/images/rapidriver-no-filter.png" />
  <img width="80%" alt="Rapid River with trilinear + 16x anisotropic filtering" src="docs/images/rapidriver-with-filter.png" />
  </p>

</details>
<details>
<summary><b>Crisis Zone and Prop Cycle</b>: fixes</summary>

- **Crisis Zone:**
  - The zone select's beam counter is read in System 23 Evolution 2's format (a line count from the start of vblank),
    so the game's own wait puts the ticker's scroll on the ticker rows only. This replaces the fixed row cut-off.
  - That wait is fast-forwarded line by line, so the screen holds 60 fps.
  - The attract demo's RULES panels ("PRESS PEDAL : GO&SHOOT", "OUT OF AMMO", ...) are shown. They are direct quads,
    and the buffer is decoded again; the full-screen quad and letterbox bars that the game keeps there with bit 15 set
    are skipped.
- **Prop Cycle:** the end-of-game replay of the player's own run is in sync again.
- **Prop Cycle:** the story intermissions and the good ending draw their whole cast. The rewrite stopped every walk of
  the animation chain at 64 nodes; the ROM has no limit, and these scenes go past it (68 nodes after day 2, up to 81
  after day 3, 71 in the ending). The last group loaded lost its last nodes: the boy's head after day 2, the old man's
  head, arms or whole upper body after day 3. `PROPCYCL_LEVEL=inter:<day>` jumps straight to the intermission after a
  day, and `PROPCYCL_NODEDUMP=<frame>` lists the chain's nodes at that frame.
- **Prop Cycle:** the attract mode plays the story introduction again ("IN THE FUTURE PEOPLE LIVE IN PEACE..." to "IS
  THE HERO OF SOLITAR!", nine scenes, about 35 seconds). It was never ported: the attract's step 14 called another
  scene's code, which ended at once, so the story was skipped. `src/game_story.c` ports it from the ROM (0x0300AC..
  0x03164C), and the sacred altar picture gets its frame number again. `PROPCYCL_SHOT_FROM` / `PROPCYCL_SHOT_TO` limit
  `PROPCYCL_SHOT_EVERY` captures to a range of frames.
- **Prop Cycle: no more flickering fountain spray and black river in the attract's ranking flight over the town** (before the
  Savior of Solitar plate): the water surface's animation frame was read wrongly (a 68020 memory-indirect address), so it
  cycled through other water models -- spray, flow, nothing -- instead of its eight still-water frames.

</details>
<details>
<summary><b>Ridge Racer 2</b>: fixes and two extra camera views</summary>

- **Ridge Racer 2:** the lap time no longer gains a minute (the 68000 X flag in the lifted code).
- **Ridge Racer 2:** the test menu's GAME OPTIONS and COIN OPTIONS change again (gas held, wheel left / right) and are saved when the
  Test switch goes off: the four `cmp2.b` of the lifted code read their bounds from a wrong address, so every step "wrapped" and the
  value flickered between two settings (namco22-decompile issue #101). `ridgera2/tools/gen/fix_cmp2b.py` rewrites them.
- **Ridge Racer 2: two extra camera views (chase near / chase far), not on the original cabinet.** The **View** button (default
  key **V**, gamepad **Y**; Controls > "Camera (extra views)") cycles cockpit -> chase (near) -> chase (far) -> cockpit, with a
  hint at the bottom of the window. They are the camera offsets of MAME's "Camera 1" / "Camera 2" cheats, applied only during a
  race (the attract demos and menus keep their own cameras); the rear-view mirror is hidden in the chase views and back in the
  cockpit. The cheats' third word (0x10000C28 = 0) is the world's priority band: at 0 the whole scene was taken for HUD pieces --
  in 16:9 the car and the track broke into pieces at the sides, and the 3D texture filter switched off -- so band 5 is used
  instead (it hides the mirror the same way). The choice is remembered (`camera = 0 | 1 | 2` in `r2_controls.cfg`).
  <p align="center">  
  <img width="80%" alt="Ridge Racer 2: Default view" src="docs/images/ridgeracer2_defaultview.png" />
  <img width="80%" alt="Ridge Racer 2: Chase view 1" src="docs/images/ridgeracer2_chaseview-1.png" />
  <img width="80%" alt="Ridge Racer 2: Chase view 2" src="docs/images/ridgeracer2_chaseview-2.png" />
  </p>
  
  [![Ridge Racer 2 alternate chase view demo gameplay](https://img.youtube.com/vi/S4O9Z_8-mvM/maxresdefault.jpg)](https://www.youtube.com/watch?v=S4O9Z_8-mvM)
- **Ridge Racer 2 / Rave Racer (and every System 22 / Super System 22 sub-window): the rear-view mirror stays inside its
  frame.** The picture spilled one pixel past the frame on the left and top: the window's edges kept their half pixel
  (`engine/slave_list.c`), where MAME holds them as whole pixels. Now the same as MAME at every resolution and in 4:3 or 16:9.

</details>
<details>
<summary><b>More fixes</b>: Motocross Go!, Alpine Racer and Alpine Surfer, Super 22 sprites and widescreen, Air Combat 22, Victory Lap, Gunmen Wars, Linux builds</summary>

- **Motocross Go! improvements**: 
   - **The attract film plays**: The film is in the data ROM (0x08D00000-0x08FC5490, 266 compressed frames); the game decodes it into the C361 character RAM "while the beam counter < 485" from just after vblank. On this board the counter is a plain line count from vblank (as on System 23 Evolution 2), not MAME's line * 2 | vblank, where it already read 960 and nothing was ever decoded (black in MAME too): beam_plain. The letter masks are colour-mode-1 polygons that stay over the text layer (MAME's direct-polygon rule): cmode1_over_text. Both flags are off for every other game.
   - **Bank and Steering on separate axes, with the whole range**.
- **Alpine Surfer: READY slides in and GO! slides out, row by row, as on the board.** The Super System 22 engine now has the
  scanline interrupt (posirq) and a text layer scrolled line by line: the game moves each pixel row of the word in its
  interrupt handler (MAME: "alpines changes x scroll mid-screen"). Other games that enable the interrupt (Air Combat 22,
  Alpine Racer, Aqua Jet, Dirt Dash) draw exactly as before. `SS22_NO_POSIRQ=1` turns it off for a comparison.
- **Rapid River and Gunmen Wars build on Linux in one step:** `rapidrvr/build.sh` and `gunwars/build.sh` (new) unpack the ROM
  zips, translate the program with Ghidra when `N22TOOLS` is set, and build; `./launch.sh rapid` / `./launch.sh gunmen` start
  them. Their import / regen scripts were Windows-only. Every `.sh` in the repository is now executable (several were not, so
  `./launch.sh` itself failed on Linux with "Permission denied").
- **Sprites of the VICS games (Air Combat 22, Armadillo Racing, Dirt Dash, Time Crisis, Tokyo Wars):** the VICS chip now works as
  on the board (MAME PR #16658): in the vblank it copies the sprites the game wrote into the sprite chip, which draws its own list. The
  guessed sprite counts and the per-game fixes are gone; sprites show one frame after the game wrote them, as on the hardware (visible in
  Air Combat 22's gunsight). `SS22_VICS_DMA=0` brings the old drawing back for a comparison.
- **Effects 2d smooth for Alpine Racer, Alpine Surfer and Cyber Cycles:** Display > Effects now smooths the snow the skis and the board throw
  up, and Cyber Cycles' sparks, gravel and tyre smoke -- every Super System 22 game has the option now. Alpine Surfer's and Cyber
  Cycles' translation scripts also run on Linux.
- **Widescreen (all Super System 22 games):** a sprite that runs past the 4:3 edges now goes on into the wider picture instead of
  stopping in a straight line. Aqua Jet's riding spray, which the game lays exactly across the 640-px screen, is continued (mirrored) out to
  the picture's edges (`edge_fill` in the game table).
- **Air Combat 22:** Display > Effects smooths the explosions and the smoke (sprite art 2100..3583). Its translation scripts
  (`airco22/tools/*.sh`) also run on Linux now.
- **Widescreen fog (System 22 games):** the depth fog of a quad past the 4:3 sides is taken as far as the frame's edge would
  see it. The fog level is the depth along the view axis, so the sky panels out to the side -- seen only in a wider picture --
  had less of it: Ridge Racer's sunset (red) and dawn (white), which are fog on the sky dome, left a blue strip of sky at the
  picture's edges. Inside the 4:3 frame nothing changes, and 4:3 is untouched.
- **Alpine Racer 2:** the title's ice block turning into the "Alpine Racer 2" ice logo is drawn. It is a point-RAM object
  (code 5) that a PDP block inside the display list writes on the fly: the block is run (MAME `simulate_slavedsp`), Super 22
  geometry reads point RAM (0xF80000), and a model's list address comes from its point word for every code, as MAME's
  `blit_polyobject`.
- **Alpine Racer from any of MAME's sets:** `alpinerd` (World AR2 Ver.D, the parent), `alpinerc` or `alpinerjc` -- the port
  was written for alpinerjc only, and MAME's parent set is a different program. `alpiner/build.sh alpinerd.zip`, then
  `alpiner/tools/import.sh` once with `N22TOOLS` set, then `alpiner/build.sh` again; `./launch.sh al` starts it. The
  seeds are per set (`seeds_<set>.txt`); alpinerd needs one (0xC688) and runs 12000 autoplay frames without a trap.
  namcoc71.zip is not needed (the DSP BIOS is built in).
- **Victory Lap builds the same way, on Windows (MSYS2) and Linux:** `victlap/build.sh victlap.zip namcoc74.zip`, then
  `victlap/tools/import.sh` once with `N22TOOLS` set, then `victlap/build.sh` again; `./launch.sh vl` starts it. Its
  scripts were Windows-only, the ROMs had to be set up by hand first, and the first import built nothing; on Linux the
  link also failed (`--stack` is a Windows-only linker option).
- **Gunmen Wars:** Added recent MAME three sets builds: `gunwars` (World, GM2 Ver. B, MAME's parent), `gunwarsj` (Japan, GM1 Ver. B)
  and `gunwarsa` (Japan, GM1 Ver. A); the program is translated from the one you have (`GW_SET=gunwarsj gunwars/build.sh ...` picks
  one when you have several).

</details>

## Setting up

1. Build the games and the launcher (below), then put the package together:
   `tools/make_arcade_kit.sh <package folder> <folder with your MAME zips>`. Each game's zips go into its own `roms`
   folder, and each game unpacks them on its first start.
2. Copy the package folder to every cabinet PC.
3. On every PC, start the game with **Full screen** under **Link** in the launcher. Press
   **Esc**, open **Network**, give each PC its own **This cabinet** number and set **Cabinets in set**. The cabinets
   find each other by themselves; **Find cabinets** lists them. Time Crisis II: cabinet 1 = left side, 2 = right.
4. Close the game on every PC and start them all again. They wait up to a minute for each other, then link.
5. In the launcher's Settings, choose the game for *Start a game when Windows starts*.

The package's `READ ME.txt` walks through all of it, and its `LAN test` folder checks a set of PCs;
[docs/ARCADE_LAN.md](docs/ARCADE_LAN.md) describes the link in more detail.

## Settings

Each game's link settings are in `link.cfg` in its folder (Time Crisis II: `tc2_link.cfg`; Gunmen Wars: the `link` lines
of `gunwars.cfg`); the game's **Network** page in its Esc menu edits them. The launcher's are in `launcher.cfg` beside it
(`auto_start`, `auto_delay`, `if_closed`, `screen`, `test_modes`, `roms`, `all_...`).

- **Picture and sound for all games** (launcher Settings): resolution, widescreen, frame rate, texture filter, redrawn textures, effects
  filter, screen type, side artwork, cabinet lights, the size of the menus, volume, the same loudness in every game, 5.1 speakers and the
  time limit, set once for every game. Each row starts as *Each game's own*, and the games' own settings files are never changed.
- **Side artwork**: your own picture goes in a `bezels` folder beside the launcher, as `all.png` or named as the game's folder
  (`bezels/Rave Racer.png`), with a see-through middle. It is in each game's Screen page too, with **Photo mode**: the game stops, the
  arrows move and zoom the picture, and Enter saves it in the game's `photos` folder.
- **Light guns in widescreen**: in Time Crisis, Time Crisis II and Crisis Zone the wider sides of the picture can be aimed at and shot
  like the rest of it (mouse, light gun or stick).
- **Time limit off** (practice): the clock stands still in Rave Racer, the Ridge Racers, Ace Driver, Victory Lap, Cyber Cycles, Armadillo
  Racing, Alpine Racer 1 and 2, Dirt Dash, Race On!, Downhill Bikers, Rapid River, 500 GP and Time Crisis II. Never in linked races.
- **Controllers** (launcher Settings): set up a steering wheel step by step, test every button and axis, and forget a wheel again.
- **Launcher look** (launcher Settings): colour themes, and your own box art in a `covers` folder (`covers/Rave Racer.png`).
- **Tell me about new versions** (launcher Settings, off by default): asks GitHub once at start and shows a line when one is out. Nothing
  is downloaded.
- **ROMs folder** (launcher Settings, or drop a folder on the launcher): the folder with your MAME zips. The folders inside it are
  searched too. The games read the zips from there: nothing is copied or changed. They have to be `.zip`, not `.7z`. If a game
  lacks something, the launcher shows exactly which files are missing.
- **The Esc menu** looks the same in every game: its logo and pages across the top, large rows, and a line along the bottom that says what the
  chosen row does. It works with the keys, a pad and the mouse, and fits itself to any window, up to 4K. *Display > Menu style* puts the
  classic menu back (*Menu size* is for that one).

| Setting | |
|---|---|
| `link` | `on` or `off` (default `off`; the launcher sets it each time it starts a game: `on` for a Link way) |
| `cabinet` | `auto` (its place in the address list) or a number |
| `cabinets`, `address1` ... `address8` | how many cabinets, and each one's address |
| `wait` | seconds to wait at power-on for a missing cabinet (default 60) |
| `lights` | the link lights: `off`, `bottom-left` (default), `bottom-centre`, `bottom-right`, `top-left`, ... |
| `if_lost` | `restart` (default) or `carry_on` when the partners are gone |
| `timing` | `new` (the original's timer) or `classic` (0.4.0's) |
| `record` | `on` (default) or `off`: the last session's inputs, `<game>_last.rec` |
| `arcade_mode` | `on` (default) hides the original's online pages; `off` brings them back |

## Version history

<details>
<summary><b>Show the version history</b></summary>

- **0.20.0** (December 2026): race your own ghost car in five racing games, start Time Crisis 1 and 2 at any stage and area, Gunmen Wars
  in English, steering help in Dirt Dash. File > Restart in every game. MAME sets that keep some files in a second zip are accepted. Smoother play in the Super
  System 22 games, Rave Racer and 500 GP.
- **0.19.0** (December 2026): black screens and very low frame rates in full screen fixed (Windows). Light guns reach the whole
  widescreen picture. Photo mode, side artwork, cabinet lights, a no-time-limit practice setting, one volume for every game, 5.1 sound,
  sound for every player in party modes, wheel set-up and a first-time setup page. Achievements in more games.
- **0.18.0** (December 2026): screen effects in every game (arcade monitors, projection screens and mirror cabinets; off by default).
  Favourites in the launcher. Centre the sticks and set one deadzone for all games. RecompLauncher opens the games directly, with party
  and linked play under File > More ways to play. Air Combat no longer keeps turning when the stick is let go, and stick directions are
  no longer cleared or reversed when they are set.
- **0.17.1** (December 2026): Crisis Zone's shadows follow the soldiers' legs, no more dotted lines on the paving, and the wall no longer
  flickers over the shelf in the first shop. The launcher always shows clearly what is chosen, and the arrows follow the layout. Game menus
  open on the File page.
- **0.17.0** (December 2026): achievements support for Ridge Racer 2, Rave Racer, Ace Driver, Victory Lap, Cyber Cycles, Armadillo Racing,
  Alpine Racer 2, Alpine Surfer and Aqua Jet. The version number on the launcher, every game's window and the Esc menu. Fixed a crash on
  Windows and Linux when a game was left running for a long time (Armadillo Racing, Cyber Sled, Driver's Eyes, Gunmen Wars, Time Crisis,
  Winning Run, Winning Run Suzuka Grand Prix, Winning Run '91). Angler King no longer stops with "I/O CONNECTION IS ERROR", and 500 GP,
  Downhill Bikers and Final Furlong 2 no longer miss the controls in some positions.
- **0.16.0** (December 2026): RecompLauncher can change each game's screen mode and graphics settings. Achievements support for Ridge Racer;
  more games will be added soon. Crash fixes in Aqua Jet, Air Combat 22, Alpine Racer, Alpine Racer 2 and Driver's Eyes.
- **0.15.0** (December 2026): one new in-game menu for every game: large rows, a line that says what each setting does, keys, pad and
  mouse, sharp on 4K, and never relying on colour alone. The games read your ROMs **from the folder you keep them in**, nothing copied, and
  a missing or wrong file is named on a clear screen. Graphics settings for all games at once. The light on rounded surfaces corrected in
  ten System 23 and Gorgon games. Prop Cycle's menu works with the keys and a pad, and Esc no longer closes the game.
- **0.14.0** (December 2026): **Final Furlong 2** (Super System 23 + GMEN), linked up to 4 cabinets, with split-screen party
  modes. Hold one button to gallop, an optional riding graph, and distant riders in full detail (the arcade's own look is a
  setting). Every polygon of it is lit the right way: MAME reads the negative parts of a surface's direction backwards.
  **RecompLauncher** support: each game starts straight from its own page. Save states loaded right after a System 23 game
  starts no longer freeze it.
- **0.13.0** (December 2026): save states in every game, pad rumble, stick turn speed, one menu layout, arcade defaults
  for new installs.
- **0.12.0** (December 2026), **the first packaged release**, for **Windows, Linux and macOS**: the launcher and every
  game now build on all three (Linux and macOS packages new and untested on real hardware). Since 0.10.3: renamed
  **Polygonizer**; merged the original project's 0.11.0 and 0.12.0 (sound that stopped for good in nine games,
  saves that were lost on Windows, the dotted lines on Rave Racer's and Ace Driver's road, Air Combat 22's crash at
  the refuelling scene) and PantaRei1983's fork (Ridge Racer, Ridge Racer 2 views, Panic Park, Downhill Bikers, 500 GP,
  texture filters). New games: **Starblade**, **Solvalou** and **Air Combat** (System 21, with the cabinet lamps and
  overhead panel), **Driver's Eyes** (three screens), **Winning Run**, **Winning Run Suzuka GP** and **Winning Run '91**
  (linked), **Motocross Go!** and **Race On!**. Launcher pictures and logos redone at one size, and a new launcher look.

- **0.10.3, later** (November 2026): **Rapid River** and **Final Furlong** (Namco Gorgon) ports. The launcher's **Link play** switch (off by
  default), controller fixes in every game (triggers can be bound and stay analogue on pedals; the left stick moves
  through menus; pad Start skips the link wait), the launcher opens games in front and in a real window, sharper logos.
  Then: **Final Furlong links up to 4 cabinets** (and a 2-cabinet test in the launcher), picture fixes checked against
  arcade footage (the island in the attract fly-over, the message board and course-map markers on top, widescreen
  backgrounds and the rider's arms, horse tails, the marshal's flag, clearer text on see-through panels), and
  **File > Restart** now restarts Time Crisis II, Crisis Zone, Gunmen Wars, Rapid River and Final Furlong instead of closing them.

- **0.10.3** (November 2026): merged the original project's 0.10.3; Prop Cycle, Dirt Dash, Time Crisis and Crisis Zone
  now built here. New: **Ace Driver: Victory Lap** (up to 4 linked) and **Air Combat 22**. The link replies out of the
  right network connection (fixes PCs with a VPN or several adapters), finds cabinets automatically and works without
  a router; the same Network page in every game; the LAN test kit; Crisis Zone widescreen and graphics fixes.
- **0.9.3** (November 2026): **Gunmen Wars** (System 23 + GMEN), linked up to 3 cabinets; the System 23 engine shared by
  Gunmen Wars and Time Crisis II (which gains party mode); **Alpine Racer 2** links 2 cabinets.
- **0.9.2** (October 2026): merged the original 0.9.1 and 0.9.2 (16:9 widescreen, session recordings). New games: Cyber
  Cycles (linked, up to 4) and Alpine Racer; Ace Driver links (up to 8). The launcher, with the automatic start and the
  restart watchdog.
- **0.9.0**: Time Crisis II twin-cabinet link, link lights for every game.
- **0.7.0**: party mode, *Arcade mode*.
- **0.5.4**: the frame timing choice.
- **0.4.0**: the first version, then called Arcade LAN: Tokyo Wars and Rave Racer, the Network page, Find cabinets, the safety net.

</details>

## Known issues

- Rare: when a cabinet is switched off without warning, the others may show a link blip of about a third of a second
  before carrying on.
- A PC that stalls for a moment (for example a laptop on battery) can briefly drop the link; it recovers by itself.
- Not yet tested with real controllers in party mode, or in a full arcade installation.
- Victory Lap: 8 linked cabinets are not yet reliable, so the launcher offers up to 4.
- Gunmen Wars: four linked cabinets are experimental (one cabinet can stall at team select); in widescreen the attract
  demo shows in 4:3.
- Linux and macOS: new in 0.12.0 and not yet played on real hardware (built on GitHub's build machines
  only). Race On!'s NamCam photo is Windows only for now. macOS: Apple Silicon only, and the programs are not signed.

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
| `docs/` | The [player's guide](docs/GUIDE.md), link details, ROM lists, pictures for this page |
| `server/` | The original project's online-play server (not needed for cabinets or LAN play) |
| `third_party/` | Nuklear, the small library that draws the menus, and the Recomp Achievements library |
| `build.sh`, `build-windows.sh`, `install-deps.sh`, `launch.sh` | The original project's build and start scripts for Prop Cycle |

</details>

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

## Licence and legal

MIT License; see `LICENSE`. Copyright of the original project is its author's; this fork's additions are under the same
licence.

This project is not affiliated with or endorsed by Bandai Namco. Tokyo Wars, Ridge Racer, Rave Racer, Ace Driver, 
Ace Driver: Victory Lap, Time Crisis, Cyber Cycles, Cyber Commando, Cyber Sled, Armadillo Racing, Alpine Racer, 
Alpine Surfer, Aqua Jet, Air Combat, Rapid River, Final Furlong, Angler King, Gunmen Wars, Panic Park, Downhill Bikers, Crisis Zone, Prop Cycle and Dirt Dash are trademarks 
of Bandai Namco Entertainment Inc. You need your own legally obtained copy of each game.

## Credits

- **[spacestate1](https://github.com/spacestate1)** for [namco22-decompile](https://github.com/spacestate1/namco22-decompile),
  the rebuilt games this fork is built on, and the long reverse-engineering work behind them. This fork would not exist
  without it. Their README is kept in [docs/ORIGINAL_README.md](docs/ORIGINAL_README.md).
- **[LuKa-86](https://github.com/LuKa-86)** for Polygonizer itself. It started as a LAN fork of namco22-decompile, to
  link real cabinets over a network, and grew into this: every game gathered behind one launcher, the cabinet link,
  and the ports of the System 21 games, Ace Driver: Victory Lap, Gunmen Wars, Final Furlong, Rapid River
  and all the other Super System 22 games.
- **[PantaRei1983](https://github.com/PantaRei1983)** for namco2x-decompile-custom,
  merged into Polygonizer: the ports of Ridge Racer, Panic Park, Downhill Bikers and 500 GP, the 3D texture filters
  and 2D effect smoothing, and a run of game fixes (Prop Cycle's attract mode and replays among them).
- **[Claude](https://github.com/claude)** (Anthropic's AI, through [Claude Code](https://claude.com/claude-code)) wrote the fork's changes, the new ports and the launcher.
- [MAME](https://www.mamedev.org) served as the reference for how the boards behave, and [Ghidra](https://ghidra-sre.org)
  made the analysis of the games' programs possible.
- Namco, for the games and the cabinets.
