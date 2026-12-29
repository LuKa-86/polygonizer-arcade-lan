<p align="center">
  <img src="docs/images/header.jpg" alt="Polygonizer: Namco's 1990s 3D arcade games, native on a PC" width="100%">
</p>

<p align="center">
  <b>Namco's 1990s 3D arcade games as native PC programs, behind one launcher.</b><br>
  Play them at home, or put a PC in place of a failing board in a real cabinet and link the cabinets over a network.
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
  <a href="docs/ARCADE_LAN.md">Cabinet link</a> &nbsp;·&nbsp;
  <a href="docs/CHANGELOG.md">Version history</a> &nbsp;·&nbsp;
  <a href="docs/BUILDING.md">Building</a>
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

**[Get the latest release](https://github.com/LuKa-86/polygonizer-arcade-lan/releases/latest)**: the launcher and every game in one package.

| System | Package | Notes |
|---|---|---|
| **Windows** 10 / 11, 64-bit | `Polygonizer-<version>-windows-x64.zip` | What runs in the cabinets |
| **Linux**, 64-bit PC | `Polygonizer-<version>-linux-x86_64.tar.gz` | Needs SDL2 and OpenGL (`sudo apt install libsdl2-2.0-0 libopengl0`). Tested in a virtual machine |

## Setting up

1. **Unpack** the package anywhere and start `Polygonizer`.
2. **Choose your ROMs folder.** The first page asks for it; **Find them for me** looks through the PC. Zips, merged sets and unpacked
   folders are recognised by what is in them, and your files are never changed. If a game lacks something, the launcher says exactly what.
3. **Pick a game and play.** Keyboard, controller, wheel, light gun or mouse. **Esc** opens the menu in every game.

The **[player's guide](docs/GUIDE.md)** covers the settings, controls, party modes, linking cabinets and what to do when something goes wrong.

<p align="center">
  <img src="docs/images/launcher.png" alt="The launcher: the games, and the ways to play the chosen one" width="85%">
</p>

## Highlights

- **Native code, not emulation**: each game's own program, translated to C, at a full 60 frames a second on ordinary PCs.
- **Linked play**: up to 4 cabinets on a network race or fight together, as the original boards did over their cable. Or 2 to 4 players
  on one PC in split screen.
- **Made for real cabinets**: wheels, guns, levers, flight sticks, force feedback and lamps, and a game that starts by itself at power-on.
- **Better than the board, if you want it**: widescreen, texture filters, CRT and projection screen effects. Every addition has an off
  switch, and the original look is one setting away.
- **Easy to live with**: save states, restart, rumble, a practice mode with no time limit, ghost cars in five racing games, and
  achievements.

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
  <tr><td><b>Rapid River</b></td><td>1997</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>White-water rafting</td></tr>
  <tr><th colspan="5" align="left"><br>System 23 <sub>· 1997 to 1999 · 6 games</sub></th></tr>
  <tr><td><b>Crisis Zone</b></td><td>1999</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>Light-gun shooter; widescreen and graphics fixes</td></tr>
  <tr><td><b>Downhill Bikers</b></td><td>1997</td><td><img src="https://img.shields.io/badge/link-up_to_4-1f6feb?style=flat-square" alt="Link: up to 4"></td><td><img src="https://img.shields.io/badge/PantaRei1983-8957e5?style=flat-square" alt="From PantaRei1983's fork"></td><td>Mountain-bike racing, with party mode for up to 4</td></tr>
  <tr><td><b>Gunmen Wars</b></td><td>1998</td><td><img src="https://img.shields.io/badge/link-up_to_3-1f6feb?style=flat-square" alt="Link: up to 3"></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>Team shoot-outs (System 23 + GMEN), NamCam photo from a webcam, party mode for 2; 4 cabinets is experimental</td></tr>
  <tr><td><b>Motocross Go!</b></td><td>1997</td><td><img src="https://img.shields.io/badge/link-up_to_4-1f6feb?style=flat-square" alt="Link: up to 4"></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>Motocross racing on three courses with two bikes, with party mode for up to 4</td></tr>
  <tr><td><b>Panic Park</b></td><td>1998</td><td><sub>1 cabinet, 2 players</sub></td><td><img src="https://img.shields.io/badge/PantaRei1983-8957e5?style=flat-square" alt="From PantaRei1983's fork"></td><td>Party mini-games for 2 players on one cabinet</td></tr>
  <tr><td><b>Time Crisis II</b></td><td>1997</td><td><img src="https://img.shields.io/badge/link-twin_cabinet-1f6feb?style=flat-square" alt="Link: twin cabinet"></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>Light-gun shooter: the left and right sides linked for two players, with party mode for 2</td></tr>
  <tr><th colspan="5" align="left"><br>Super System 23 <sub>· 1998 · 4 games</sub></th></tr>
  <tr><td><b>500 GP</b></td><td>1998</td><td><img src="https://img.shields.io/badge/link-up_to_4-1f6feb?style=flat-square" alt="Link: up to 4"></td><td><img src="https://img.shields.io/badge/PantaRei1983-8957e5?style=flat-square" alt="From PantaRei1983's fork"></td><td>Motorbike Grand Prix racing, with party mode for up to 4</td></tr>
  <tr><td><b>Angler King</b></td><td>1998</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/original_project-6e7681?style=flat-square" alt="From the original project"></td><td>Sea fishing with rod and reel; captions redrawn in English in the game's own style</td></tr>
  <tr><td><b>Final Furlong 2</b></td><td>1998</td><td><img src="https://img.shields.io/badge/link-up_to_4-1f6feb?style=flat-square" alt="Link: up to 4"></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>Horse racing on a rocking saddle (Super System 23 + GMEN), a Gallop button for keyboard and pad</td></tr>
  <tr><td><b>Race On!</b></td><td>1998</td><td><sub>1 cabinet</sub></td><td><img src="https://img.shields.io/badge/new_in_Polygonizer-e08a00?style=flat-square" alt="New in Polygonizer"></td><td>Bumper-car racing (Super System 23 + GMEN), NamCam photo from a webcam or a photo file (Windows)</td></tr>
</table>

## Cabinet link

Copy the package to every PC, join them with a network switch, and start the game with **Link: Full screen** on each. The cabinets find
each other. The [guide](docs/GUIDE.md#5-linking-cabinets) has the steps, and [ARCADE_LAN.md](docs/ARCADE_LAN.md) the detail. Tokyo Wars,
Rave Racer, Cyber Cycles, Time Crisis II and Gunmen Wars have been tested across three real PCs, the other linked games on one.

## Known issues

- Rare: a cabinet switched off without warning can show the others a short link blip before they carry on.
- A PC that stalls for a moment (a laptop on battery, for example) can briefly drop the link; it recovers by itself.
- Gunmen Wars: four linked cabinets are experimental. In widescreen, the attract demo shows in 4:3.
- Race On!'s NamCam photo is Windows only.
- Not yet tested in a full arcade installation.

## Building

[docs/BUILDING.md](docs/BUILDING.md) has the build steps and a map of the folders. The game programs are translated from your own ROMs and
are never stored here. [docs/TECHNICAL_NOTES.md](docs/TECHNICAL_NOTES.md) lists what was changed and fixed in each game, and
[docs/CHANGELOG.md](docs/CHANGELOG.md) every version.

> **Project status:** a hobby project, with no regular updates or support. Bug reports and pull requests are welcome but
> may not get picked up. You are welcome to fork it under the same licence (MIT).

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
