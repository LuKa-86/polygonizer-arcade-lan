# Polygonizer player's guide

Everything you need to play: setting up, the launcher and its settings, party modes, linked cabinets and the
menu inside each game. New here? Read **[1. Getting started](#1-getting-started)** first; the rest you can look up when you need it.

**Contents**

1. [Getting started](#1-getting-started)
2. [The launcher](#2-the-launcher)
3. [Ways to play](#3-ways-to-play)
4. [Party modes: several players on one PC](#4-party-modes-several-players-on-one-pc)
5. [Linking cabinets](#5-linking-cabinets)
6. [Launcher settings](#6-launcher-settings)
7. [Inside a game: keys and the Esc menu](#7-inside-a-game-keys-and-the-esc-menu)
8. [Running a real cabinet](#8-running-a-real-cabinet)
9. [When something goes wrong](#9-when-something-goes-wrong)

---

## 1. Getting started

1. **Download** the package for your system from the [latest release](https://github.com/LuKa-86/polygonizer-arcade-lan/releases/latest)
   and unpack it anywhere. Linux and macOS: read `READ ME FIRST - Linux and macOS.txt` in the package too.
2. **Add the games.** The package holds no game data: you need your own MAME ROMs. Start `Polygonizer`, press **S** for
   Settings, open **ROMs folder** and choose the folder your ROMs are in. That is all: the launcher recognises them by what is
   in them, so renamed zips, merged sets, unpacked folders and `.7z` files are fine too. **Find them for me** looks through the
   PC when you do not know where they are. (You can still put a game's zips in its own `games/<Game>/roms` folder instead; the
   package's `READ ME.txt` lists them.) A game unpacks its ROMs the first time it starts, which can take a minute.
3. **Play.** Pick a game on the left, pick **Full screen** on the right,
   press Enter.

That's it for playing at home. Everything below is optional.

## 2. The launcher

The games are listed on the left; the chosen game's picture and its ways to play are on the right.

| Do this | Keyboard | Controller | Mouse |
|---|---|---|---|
| Move | Arrow keys | D-pad or left stick | Point |
| Start / choose | Enter | A or Start | Click |
| Back | Esc | B or Back | |
| Add to / take out of the favourites | F | X | Click the star |
| Open / close Settings | S or F1 | Y | |
| Launcher full screen / window | F11 | | |

Favourites come first in the list, under their own heading. The launcher opens on the game you played last.

When a game starts, the launcher steps aside. When you close the game, it comes back.

## 3. Ways to play

Each game lists the ways it can be played. Not every game has every way.

| Way | What it does |
|---|---|
| **Full screen** | The normal choice. The game plays on its own. |
| **Window** | The same in a window: handy for trying settings. |
| **Party: 2 or 4 players** | Split screen on one PC, one controller per player. See [section 4](#4-party-modes-several-players-on-one-pc). |
| **Link: Full screen / Window** | Joins the other cabinets on the network. See [section 5](#5-linking-cabinets). |
| **Test: 2 / 4 cabinets** | Several linked copies in windows on this PC, to check that link play works without a second machine. Hidden until **Settings > Test modes** is set to Shown. |

Games with special screens have their own ways:

- **Driver's Eyes:** *Three screens* (one copy on each of three monitors, as the real machine's three screens),
  *Centre screen only* (one monitor), or *Three screens on one monitor* (side by side).
- **Time Crisis II:** *Left side (red player)*, *Right side (blue player)*, *Both sides on one PC* (2 monitors and
  2 guns), *Test: both sides*, and Party.

Closing one window of a Party or Test set closes all of them.

## 4. Party modes: several players on one PC

Party modes put 2 or 4 players on one PC, on a split screen, each with their own controls. Under the hood each
player gets their own copy of the game, linked to the others exactly as real cabinets would be.

**Before you start:** connect the controllers, then open the launcher (a controller plugged in later may not be seen).

| Choice | Who plays with what |
|---|---|
| Party: 2 players, keyboard and controller | Player 1 on the keyboard, player 2 on a controller |
| Party: 2 players, 2 controllers | One controller each |
| Party: 4 players, keyboard and 3 controllers | Player 1 on the keyboard, players 2 to 4 on controllers |
| Party: 4 players, 4 controllers | One controller each |

You hear player 1's game. **Settings > Sound with several players on this PC** can play every player's at once.

**Games with party modes**

- **Up to 4 players:** 500 GP, Ace Driver, Ace Driver: Victory Lap, Armadillo Racing, Cyber Cycles, Downhill Bikers,
  Motocross Go!, Rave Racer, Ridge Racer 2, Tokyo Wars
- **2 players:** Alpine Racer 2, Cyber Commando, Cyber Sled, Gunmen Wars, Time Crisis II

In Gunmen Wars and Time Crisis II, the keyboard player also uses the mouse to aim.

To change which button does what, press **Esc** in the player's window and open **Controls** (see [section 7](#7-inside-a-game-keys-and-the-esc-menu)).

## 5. Linking cabinets

Many games link two or more cabinets over an ordinary network, as the original machines did with their link cable.
The games table in the [README](../README.md#the-games) shows how many cabinets each game links.

1. Copy the **whole package folder** to every PC. Every PC must run the same version.
2. Connect the PCs to one network switch with cables (Wi-Fi works for a quick test, but short pauses can drop the link).
3. On **every** PC, start the game with **Link: Full screen**. Press **Esc** and open the **Network** page. Give each
   PC its own **This cabinet** number (1, 2, 3...) and set **Cabinets in set** to how many there are. The cabinets find each
   other by themselves; **Find cabinets** lists them.
4. Close the game on every PC and start them all again. Each waits up to a minute for the others, then they link.
   Press Start (or S) to stop waiting and play alone this time.
5. Windows asks the first time whether the game may use the network: allow it. The package's
   `Allow through firewall.bat` does it for every game at once.

**Full screen** and **Window** always play alone; only the **Link** ways join other cabinets.

**The link lights** in a corner of a linked game show who can hear whom:

| Light | Meaning |
|---|---|
| Blue | This cabinet (flickers as it sends) |
| Green | That cabinet and this one hear each other |
| Amber | One way only: that cabinet is heard but cannot hear this one |
| Red | Nothing heard from that cabinet |
| Grey | Not in this set |

The package's `LAN test` folder checks a set of PCs before you play. [ARCADE_LAN.md](ARCADE_LAN.md) explains the link in depth.

## 6. Launcher settings

Press **S** (or **Y** on a controller) in the launcher.

| Setting | What it is for |
|---|---|
| **Games** | |
| **ROMs folder** | Where your ROMs are. Also **Find them for me** and **Look again** |
| **Picture and sound** | Resolution, widescreen, frame rate, texture filter, screen type, volume and more, set once for every game |
| **Controllers** | Shows the sticks and buttons as they move, and centres a stick if a game steers or aims by itself |
| **Menu reminder when a game starts** | With a controller connected, each game says for a few seconds how to open its menu. Off hides that |
| **This launcher** | |
| **Launcher look** | Full screen or a window, the colours, and screenshots or your own box art |
| **Tell me about new versions** | On: asks GitHub once at each start whether a newer version is out. Nothing is downloaded |
| **First-time setup** | The page that opens the first time |
| **Cabinet** | |
| **Start a game when Windows starts** | When the PC signs in, the launcher opens, counts down and starts this game. Set Windows to sign in by itself too |
| **Countdown before it starts** | How long that countdown waits. Any key or button during it opens the menu instead |
| **When that game closes** | Restart it, so a cabinet always returns to its attract mode, or return to the launcher |
| **Linked play** | |
| **Sound with several players on this PC** | Player 1 only, or every player's own game heard at once |
| **Link status lights** | The small link lights described in [section 5](#5-linking-cabinets), and their corner |
| **This PC's network address** | The address to type into the other cabinets' Network page if you ever set the addresses by hand |
| **Testing** | |
| **Test modes** | Shows the *Test* ways to play (several linked windows on one PC) |
| **Session recordings** | On: each game keeps its last session's inputs (a few KB) so a problem can be replayed. Off keeps none |

These are saved in `launcher.cfg` beside the launcher.

## 7. Inside a game: keys and the Esc menu

**Keys that work in every game**

| Key | What it does |
|---|---|
| **Esc** | Opens and closes the game's menu (it never quits the game) |
| **F11** or **Alt+Enter** | Full screen / window |
| **F9** | Saves a *capture*: a picture plus the game's exact state, for reporting a glitch |
| **F12** | Saves a plain screenshot |
| **F2** | The arcade test switch: opens the game's own test menu, as on the real machine. F2 again leaves it |
| **Page Up, Page Down, Home, End** | In a game's test menu: move up and down, choose (Home) and back (End), the same keys in every game |
| **F5 / F4** | Save state / load state |
| **5 / 1 / 9** | Usually coin / start / service (each game's Controls page shows its own) |

In the menu use the arrow keys or the mouse; File > Exit (or Alt+F4) closes the game.

**The Esc menu pages.** Every game has the first five; the others appear in the games they belong to.

| Page | What is on it |
|---|---|
| **File** | Resume, Save state, Load state, Restart, Exit |
| **Display** | Widescreen on or off, window size, resolution, aspect ratio and scaling; **3D texture filter** (Off is the arcade look; bilinear and trilinear smooth the 3D) and **Anisotropic filter**; **Effects** smoothing for dust, mud and spray; frame rate and frame timing; brightness and contrast; crosshair and crosshair image in gun games; **Widescreen HUD** (scores at the screen edges or in the original 4:3 centre) |
| **Screen** | Shows the picture as a real cabinet's screen did. **Screen type**: Off (the default), 29, 33 and 25-inch arcade monitors, a flat one, a worn one, 50-inch projection, a worn projection, a big-screen projector and a mirror cabinet. **Strength**, and each effect on its own: scan lines, phosphors, curved glass, softness, glow, colour fringes, dark corners, reflection. In light-gun games the glass stays flat unless you curve it. The looks are made by eye, not measured from a particular monitor |
| **Audio** | Volume and the game's speakers |
| **Controls** | Every key, button and axis, changed by choosing a row and pressing the new key. Wheels, pedals, guns and sticks are set here too. **Test mode** and **Service button** come first. In the driving games with a wheel motor, **Pad rumble** chooses between everything (road and all) and only crashes and landings |
| **Controls > Centre the sticks** | If a game steers, flies or aims by itself: let go of both sticks, then press Enter here. It counts for every game. *Deadzone, all games*, under it, is for a stick that will not stay still. Both are also in the launcher's **Settings > Controllers**, which shows the sticks as they move |
| **File > More ways to play** | In a game started from RecompLauncher: closes it and shows its party and linked ways to play. To see those first every time, set **Play opens** to *Ways to play* in RecompLauncher's settings for Polygonizer |
| **Network** | Link play on or off, this cabinet's number, cabinets in set, how long to wait for a missing cabinet, and what to do if the link is lost. Only in games that link |
| **Online** | The original project's online play. Hidden while *Arcade mode* is on (the default) |
| **Cabinet** (System 21 games: Starblade, Solvalou, Air Combat, Driver's Eyes, Winning Run) | The real cabinet's extras; the rows differ by game. Starblade, for example: **Lamp flashes** and **Vibration**, **Screen filter** (None, CRT + mirror, Plastic mirror), **Glass glare**, **Screen shape** (Flat, Curved, Concave) and **Shape strength**, and the mouse pointer. Solvalou adds the deluxe cabinet's overhead panel and light bar |
| **Subtitles** (System 23 games with Japanese text) | English captions |
| **Options** (Gunmen Wars, Race On!) | The **NamCam** photo (webcam, a photo file or off) and game-specific choices |
| Game pages (Dirt Dash, 500 GP, Panic Park) | That game's own display or control choices. Panic Park: whether the lever **stays** where the d-pad or keys leave it or **springs back** to the middle, and how fast it moves (its Game page). |

Every new effect is optional: the original arcade look is always one setting away.

Settings are saved in the game's folder, so each cabinet keeps its own.

## 8. Running a real cabinet

- **Start by itself:** in the launcher's Settings, choose the game under *Start a game when Windows starts*, keep
  *When the game closes* on *Restart the game*, and set Windows to sign in automatically. Choose a **Link** way there
  if the cabinet is linked.
- **Video:** the games draw at the PC's screen resolution. An original 15 kHz arcade monitor needs a converter from
  the PC's output, or fit an LCD.
- **Controls:** wheels, pedals, guns and buttons go through an encoder board the PC sees as a keyboard, joystick or
  controller. Set them once on each game's Esc menu > **Controls** page, then calibrate in the game's own test menu (F2).
- **Sound:** the PC's audio output to the cabinet's amplifier.
- **Always full screen** in a cabinet: a window can stutter on a modest PC and drop a link of three or more cabinets.

## 9. When something goes wrong

- **Look at the logs.** Each game writes a log in its folder; the launcher writes `launcher.log` beside itself.
  Lines starting with `[LINK]` say which cabinets a game can hear.
- **The game tells you in words** on its menu, waiting screen and title bar: for example "Cabinet 3 can't hear this
  PC", "SET-UP DIFFERS" or "DIFFERENT VERSION" (copy the same package to every PC).
- **Saw a glitch?** Press **F9** at that moment. The capture goes in the game's `captures` folder; attach it to your report.
- **A game crashed?** It keeps its log (`crash.log`, and `crash.rec` where it has one) in its folder: attach those. Turn on **Session recordings** in the launcher's Settings first if the crash happens again, so it can be replayed exactly.
- **Report it** on the [issues page](https://github.com/LuKa-86/polygonizer-arcade-lan/issues) with the logs and captures.
