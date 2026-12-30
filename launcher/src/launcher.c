/*
 * launcher.c -- "Polygonizer.exe": the package's front end (Windows).
 *
 * Full screen, like a cabinet's own menu: the games down the left, the chosen one's picture and how to play it on the right.
 * Keyboard (arrows, Enter, Esc), a game controller (D-pad / stick, A, B) or the mouse. The package beside it:
 *
 *   Polygonizer.exe       this program, and its settings: launcher.cfg
 *   games\<Game>\                  each game's program (<Name>.exe, or <Name>-LAN.exe with LAN play), its own roms\ folder and settings (link.cfg)
 *   advanced\                      one .bat per way to play (written by --write-advanced): the same as this menu's buttons
 *
 * SET UP AND FORGET: Settings > "Start a game when Windows starts" picks a game and a way to play it. Windows then starts this
 * program with --auto at sign-in (HKCU ...\Run), it counts down (any key or button gives the menu instead) and starts the
 * game; if the game ever closes, it is started again after a few seconds (Settings > "If the game closes"). A game that
 * restarts itself (the link's safety net) is noticed by its program path, so it is never started twice.
 *
 *   --auto                 the start-up countdown, as Windows runs it
 *   --window               in a window instead of full screen (also Settings > Launcher screen)
 *   --write-advanced DIR   write the .bat launchers into DIR and exit
 *   --list                 print every game and way to play, and exit
 */
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdarg.h>
#include <time.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <tlhelp32.h>
#include <shlobj.h>
#include <iphlpapi.h>
#include <winhttp.h>
#define PS "\\"                           /* the path separator */
#define EXE_SUFFIX ""
#else                                     /* Linux and macOS: the same launcher, the games' programs without ".exe" */
#include <unistd.h>
#include <signal.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#ifdef __APPLE__
#include <libproc.h>
#endif
#define PS "/"
#define EXE_SUFFIX ".exe"                 /* stripped from the table's program names (game_exe) */
#ifndef MAX_PATH
#define MAX_PATH 4096
#endif
#define _stricmp strcasecmp
#endif
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <SDL2/SDL_syswm.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_IMPLEMENTATION
#define NK_SDL_GL2_IMPLEMENTATION
#include "../../engine/eng_stick.h"
#include "../../engine/eng_png.h"
#include "../../third_party/nuklear.h"
#include "../../third_party/nuklear_sdl_gl2.h"

#define APP_NAME   "Polygonizer"
#ifdef _WIN32
#define RUN_VALUE  L"Polygonizer"         /* the HKCU Run value's name */
/* (its names before the renames: removed when auto start is set or cleared) */
static const wchar_t *const run_value_old[] = { L"Polygonizer Arcade LAN", L"Namco 22 Arcade LAN" };
#endif

/* ---- THE GAMES AND THE WAYS TO PLAY THEM ------------------------------------------------------------------------------
 * A way to play starts one or more copies of the game (copies on one PC: "try" and party modes), in the game's folder.
 * Per copy: the command line after the program, and environment settings ("NAME=value;NAME=value"). */
#define MAXCOPY 8
typedef struct { const char *args, *env; } copy_t;
typedef struct {
    const char *label, *hint;
    bool auto_ok;                       /* offered for the automatic start (a cabinet's normal way to run) */
    int n; copy_t c[MAXCOPY];
    bool link;                          /* a "Link: " way (add_link_ways) */
} way_t;
typedef struct {
    const char *id, *name, *year, *folder, *exe, *line1, *line2, *cfg;   /* cfg: its link settings file (NULL = none) */
    int nmodes; way_t m[12];
} game_t;

/* THE WAYS TO PLAY. One wording for every game: a linked cabinet (full screen / window), the tests that run linked copies on this PC,
 * and the split-screen Party modes. Index 0 (and Time Crisis II's first three) are the ones offered for the automatic start: the
 * automatic start is saved as game id + way number, so a new way goes after the others or keeps the numbers of those before it. */
#define M_NET_FULL(roms) { "Full screen", "The normal choice for a cabinet. It plays on its own.", true, 1, \
        { { roms " --fullscreen", NULL } } }
#define M_NET_WIN(roms)  { "Window", "The same in a window, for setting up and testing.", false, 1, \
        { { roms " --window", NULL } } }
#define M_TRY2(roms)     { "Test: 2 cabinets", "Opens 2 linked windows side by side. Click a window to play in it.", false, 2, \
        { { roms " --window 1 --link 1 --link-cabinets 2", NULL }, { roms " --window 1 --link 2 --link-cabinets 2 --mute", NULL } } }
#define M_TRY4(roms)     { "Test: 4 cabinets", "Opens 4 linked windows in a grid. Only cabinet 1 has sound.", false, 4, \
        { { roms " --window 1 --link 1 --link-cabinets 4", NULL }, { roms " --window 1 --link 2 --link-cabinets 4 --mute", NULL }, \
          { roms " --window 1 --link 3 --link-cabinets 4 --mute", NULL }, { roms " --window 1 --link 4 --link-cabinets 4 --mute", NULL } } }
#define M_PARTY2K(roms)  { "Party: 2 players, keyboard and controller", \
        "Split screen on this PC: player 1 on the keyboard, player 2 on a controller. Connect the controller first.", false, 2, \
        { { roms " --window 1 --link 2 --link-cabinets 2 --party --pad 1 --mute", NULL }, { roms " --window 1 --link 1 --link-cabinets 2 --party --pad 0", NULL } } }
#define M_PARTY2P(roms)  { "Party: 2 players, 2 controllers", "Split screen on this PC, one controller each. Connect the controllers first.", false, 2, \
        { { roms " --window 1 --link 2 --link-cabinets 2 --party --pad 2 --mute", NULL }, { roms " --window 1 --link 1 --link-cabinets 2 --party --pad 1", NULL } } }
#define M_PARTY4K(roms)  { "Party: 4 players, keyboard and 3 controllers", \
        "Split screen on this PC: player 1 on the keyboard, players 2 to 4 on controllers. Connect the controllers first.", false, 4, \
        { { roms " --window 1 --link 2 --link-cabinets 4 --party --pad 1 --mute", NULL }, { roms " --window 1 --link 3 --link-cabinets 4 --party --pad 2 --mute", NULL }, \
          { roms " --window 1 --link 4 --link-cabinets 4 --party --pad 3 --mute", NULL }, { roms " --window 1 --link 1 --link-cabinets 4 --party --pad 0", NULL } } }
#define M_PARTY4P(roms)  { "Party: 4 players, 4 controllers", "Split screen on this PC, one controller each. Connect the controllers first.", false, 4, \
        { { roms " --window 1 --link 2 --link-cabinets 4 --party --pad 2 --mute", NULL }, { roms " --window 1 --link 3 --link-cabinets 4 --party --pad 3 --mute", NULL }, \
          { roms " --window 1 --link 4 --link-cabinets 4 --party --pad 4 --mute", NULL }, { roms " --window 1 --link 1 --link-cabinets 4 --party --pad 1", NULL } } }
#define M_SOLO_FULL(roms) { "Full screen", "The normal choice for a cabinet.", true, 1, { { roms " --fullscreen", NULL } } }
#define M_SOLO_WIN(roms, w) { "Window", "The same in a window.", false, 1, { { roms " --window" w, NULL } } }
#define NET_MODES(roms) M_NET_FULL(roms), M_NET_WIN(roms), M_TRY2(roms), M_TRY4(roms), M_PARTY2K(roms), M_PARTY2P(roms), M_PARTY4K(roms), M_PARTY4P(roms)
/* THE SAME WAYS FOR A SYSTEM 23 GAME ON FINAL FURLONG'S LINK (finfurl/src/ff_link.c: Motocross Go!, 500 GP): each copy is told its cabinet by
 * <env>=cabinet:cabinets:port, runs in its own folder (try-N) and window N of M; pad = its controller (none = the keyboard) */
#define S23C(env, port, i, n, pad, more) { "--window", env "=" #i ":" #n ":" port ";S23_CABINET_DIR=try-" #i ";S23_WINPOS=" #i "/" #n ";S23_PAD=" pad more }
#define S23_NET_MODES(env, port) \
    { "Full screen", "The normal choice for a cabinet. It plays on its own.", true, 1, { { "--window --fullscreen", NULL } } }, \
    { "Window", "The same in a window, for setting up and testing.", false, 1, { { "--window", NULL } } }, \
    { "Test: 2 cabinets", "Opens 2 linked windows side by side. Controller 1 plays the left, controller 2 the right; the keyboard plays the window you click.", false, 2, \
      { S23C(env, port, 1, 2, "0", ""), S23C(env, port, 2, 2, "1", ";S23_MUTE=1") } }, \
    { "Test: 4 cabinets", "Opens 4 linked windows in a grid, controllers 1 to 4. Only cabinet 1 has sound.", false, 4, \
      { S23C(env, port, 1, 4, "0", ""), S23C(env, port, 2, 4, "1", ";S23_MUTE=1"), S23C(env, port, 3, 4, "2", ";S23_MUTE=1"), S23C(env, port, 4, 4, "3", ";S23_MUTE=1") } }, \
    { "Party: 2 players, keyboard and controller", "Split screen on this PC: player 1 on the keyboard (left), player 2 on a controller (right). Connect the controller first.", false, 2, \
      { S23C(env, port, 1, 2, "none", ";S23_PARTY=1"), S23C(env, port, 2, 2, "0", ";S23_PARTY=1;S23_MUTE=1") } }, \
    { "Party: 2 players, 2 controllers", "Split screen on this PC, one controller each (controller 1 left, controller 2 right). Connect the controllers first.", false, 2, \
      { S23C(env, port, 1, 2, "0", ";S23_PARTY=1"), S23C(env, port, 2, 2, "1", ";S23_PARTY=1;S23_MUTE=1") } }, \
    { "Party: 4 players, keyboard and 3 controllers", "Split screen on this PC: player 1 on the keyboard, players 2 to 4 on controllers. Connect the controllers first.", false, 4, \
      { S23C(env, port, 1, 4, "none", ";S23_PARTY=1"), S23C(env, port, 2, 4, "0", ";S23_PARTY=1;S23_MUTE=1"), S23C(env, port, 3, 4, "1", ";S23_PARTY=1;S23_MUTE=1"), \
        S23C(env, port, 4, 4, "2", ";S23_PARTY=1;S23_MUTE=1") } }, \
    { "Party: 4 players, 4 controllers", "Split screen on this PC, one controller each. Connect the controllers first.", false, 4, \
      { S23C(env, port, 1, 4, "0", ";S23_PARTY=1"), S23C(env, port, 2, 4, "1", ";S23_PARTY=1;S23_MUTE=1"), S23C(env, port, 3, 4, "2", ";S23_PARTY=1;S23_MUTE=1"), \
        S23C(env, port, 4, 4, "3", ";S23_PARTY=1;S23_MUTE=1") } }

static game_t games[] = {                 /* (add_link_ways adds to it at start-up) */
    { "500gp", "500 GP", "1998", "500 GP", "500GP.exe",
      "Grand Prix motorbike racing on a full-size ride-on bike: lean it into the corners and fight for position in a pack of riders. Up to 4 cabinets can link and race each other. Set the link up in the Esc menu, Network page. The first time, calibrate the controls once in the test menu (F2).",
      "Keys: 5 coin  \xC2\xB7  1 start  \xC2\xB7  Left / Right lean  \xC2\xB7  Up throttle  \xC2\xB7  Down brake  \xC2\xB7  V view  \xC2\xB7  Esc menu", "500gp.cfg",
      8, { S23_NET_MODES("GP_LINK", "23480") } },
    { "acedrive", "Ace Driver", "1994", "Ace Driver", "AceDriver-LAN.exe",
      "Wheel-to-wheel formula racing at very high speed, built around racing other people. Linked cabinets share one race: up to 4 is tested, more than 4 is experimental.",
      "Keys: 5 coin (2 per credit)  \xC2\xB7  arrows steer  \xC2\xB7  X accelerate  \xC2\xB7  Z brake  \xC2\xB7  A / S shift  \xC2\xB7  V view  \xC2\xB7  Esc menu", "link.cfg",
      9, { M_NET_FULL("roms"), M_NET_WIN("roms"), M_TRY2("roms"), M_TRY4("roms"),
        { "Test: 8 cabinets (experimental)", "Opens 8 small linked windows. Only cabinet 1 has sound. Needs a powerful PC; not guaranteed to keep up.", false, 8, {
            { "roms --window 1 --link 1 --link-cabinets 8", NULL }, { "roms --window 1 --link 2 --link-cabinets 8 --mute", NULL },
            { "roms --window 1 --link 3 --link-cabinets 8 --mute", NULL }, { "roms --window 1 --link 4 --link-cabinets 8 --mute", NULL },
            { "roms --window 1 --link 5 --link-cabinets 8 --mute", NULL }, { "roms --window 1 --link 6 --link-cabinets 8 --mute", NULL },
            { "roms --window 1 --link 7 --link-cabinets 8 --mute", NULL }, { "roms --window 1 --link 8 --link-cabinets 8 --mute", NULL } } },
        M_PARTY2K("roms"), M_PARTY2P("roms"), M_PARTY4K("roms"), M_PARTY4P("roms") } },
    { "victlap", "Ace Driver: Victory Lap", "1996", "Ace Driver Victory Lap", "VictoryLap-LAN.exe",
      "The 1996 sequel to Ace Driver. Instead of one race you drive a three-round championship, on your own or against up to 3 other linked cabinets.",
      "Keys: 5 coin (2 per credit)  \xC2\xB7  arrows steer  \xC2\xB7  X accelerate  \xC2\xB7  Z brake  \xC2\xB7  A / S shift  \xC2\xB7  V view  \xC2\xB7  Esc menu", "link.cfg",
      8, { NET_MODES("roms") } },   /* (8 cabinets link, but 8 windows on one PC did not keep up: left out) */
    { "aircomb", "Air Combat", "1992", "Air Combat", "AirCombat.exe",
      "The first Air Combat, from 1992: jet-fighter dogfights with a gun and missiles. This is the original US version on System 21 hardware, made before Air Combat 22.",
      "Controls: mouse, stick or arrows fly  \xC2\xB7  W / S (or right stick) throttle  \xC2\xB7  left button (or Ctrl) gun  \xC2\xB7  right button (or Alt) missile  \xC2\xB7  5 coin (4 a credit)  \xC2\xB7  1 start  \xC2\xB7  Esc menu", NULL,
      2, { M_SOLO_FULL("extracted"), M_SOLO_WIN("extracted", "") } },
    { "airco22", "Air Combat 22", "1995", "Air Combat 22", "AirCombat22.exe",
      "The 1995 follow-up to Air Combat on much more powerful hardware, with detailed scenery and aircraft. Fly a set of missions against enemy fighters with gun and missiles, for one cabinet.",
      "Keys: 5 coin  \xC2\xB7  Enter start / view  \xC2\xB7  arrows fly  \xC2\xB7  W boost  \xC2\xB7  S brake  \xC2\xB7  Space gun  \xC2\xB7  Alt missile  \xC2\xB7  Esc menu", NULL,
      2, { M_SOLO_FULL("roms"), M_SOLO_WIN("roms", " 2") } },
    { "alpiner", "Alpine Racer", "1995", "Alpine Racer", "AlpineRacer.exe",
      "Stand on a pair of skis and race down the mountain, leaning into every turn and beating the clock to each checkpoint. One of Namco's best-known ride-on games, for one cabinet.",
      "Keys: 5 coin  \xC2\xB7  Enter decide / change view  \xC2\xB7  Z, X select  \xC2\xB7  arrows ski  \xC2\xB7  Esc menu", NULL,
      2, { M_SOLO_FULL("roms"), M_SOLO_WIN("roms", " 2") } },
    { "alpinr2", "Alpine Racer 2", "1996", "Alpine Racer 2", "AlpineRacer2-LAN.exe",
      "More skiing than the first game: choose racing, gate racing, free skiing or moguls. Two cabinets can link, so two skiers race each other head to head.",
      "Keys: 5 coin  \xC2\xB7  Enter decide / change view  \xC2\xB7  Z, X select  \xC2\xB7  arrows ski  \xC2\xB7  Esc menu", "link.cfg",
      5, { M_NET_FULL("roms"), M_NET_WIN("roms"), M_TRY2("roms"), M_PARTY2K("roms"), M_PARTY2P("roms") } },
    { "alpines", "Alpine Surfer", "1996", "Alpine Surfer", "AlpineSurfer.exe",
      "The snowboarding member of the Alpine family. Stand on the board and carve down the slopes, either riding freely or racing through the gates, for one cabinet.",
      "Keys: 5 coin  \xC2\xB7  Enter decide / change view  \xC2\xB7  Z, X select  \xC2\xB7  arrows ride  \xC2\xB7  Esc menu", NULL,
      2, { M_SOLO_FULL("roms"), M_SOLO_WIN("roms", " 2") } },
    { "aking", "Angler King", "1998", "Angler King", "AnglerKing.exe",
      "Sea fishing with a real rod and reel: cast, wait for the bite, then fight the fish in. The Japanese captions have been redrawn in English. The original project's game, running on this package's System 23 engine.",
      "Controls: mouse / arrows / stick aim the rod  \xC2\xB7  left button or Space casts and selects  \xC2\xB7  hold R to reel  \xC2\xB7  5 coin  \xC2\xB7  Esc menu", NULL,
      2, { { "Full screen", "The normal choice for a cabinet.", true, 1, { { "--window --fullscreen", NULL } } },
           { "Window", "The same in a window.", false, 1, { { "--window", NULL } } } } },
    { "aquajet", "Aqua Jet", "1996", "Aqua Jet", "AquaJet.exe",
      "Jet-ski racing on a ride-on machine. Lean your weight to turn, take the jumps and beat the clock on the novice or expert course, for one cabinet.",
      "Keys: 5 coin  \xC2\xB7  Enter start / view  \xC2\xB7  arrows lean  \xC2\xB7  Up throttle  \xC2\xB7  Z / X lean forward / back  \xC2\xB7  Esc menu", NULL,
      2, { M_SOLO_FULL("roms"), M_SOLO_WIN("roms", " 2") } },
    { "adillor", "Armadillo Racing", "1997", "Armadillo Racing", "ArmadilloRacing-LAN.exe",
      "You are an armadillo, curled up into a ball and racing downhill, rolled along by a trackball. Up to 4 linked cabinets race as the red, blue, yellow and green armadillos.",
      "Controls: mouse, trackball or arrows roll  \xC2\xB7  touchpad: two-finger scroll  \xC2\xB7  5 coin  \xC2\xB7  1 start  \xC2\xB7  Esc menu", "link.cfg",
      8, { NET_MODES("roms") } },
    { "crszone", "Crisis Zone", "1999", "Crisis Zone", "CrisisZone.exe",
      "The Time Crisis spin-off with a machine gun and a riot shield. Hold the pedal to come out shooting and let go to hide behind the shield, as you clear the building of gunmen. The original project's build.",
      "Controls: mouse or light gun aims and shoots  \xC2\xB7  the pedal takes cover  \xC2\xB7  Esc menu", NULL,
      2, { { "Full screen", "The normal choice for a cabinet.", true, 1, { { "--window --fullscreen", NULL } } },
           { "Window", "The same in a window.", false, 1, { { "--window", NULL } } } } },
    { "cybrcomm", "Cyber Commando", "1994", "Cyber Commando", "CyberCommando-LAN.exe",
      "Robot battles in 3D arenas, with guns and missiles. Play alone against the computer, or link 2 cabinets and fight each other.",
      "Keys: 5 coin (2 per credit)  \xC2\xB7  arrows move  \xC2\xB7  Z fire  \xC2\xB7  X missile  \xC2\xB7  C view  \xC2\xB7  Esc menu", "link.cfg",
      5, { M_NET_FULL("roms"), M_NET_WIN("roms"), M_TRY2("roms"), M_PARTY2K("roms"), M_PARTY2P("roms") } },
    { "cybrcycc", "Cyber Cycles", "1995", "Cyber Cycles", "CyberCycles-LAN.exe",
      "Futuristic motorbike racing on a ride-on bike that you lean into the corners, with the bikes flat out from start to finish. Up to 4 cabinets can link and race each other.",
      "Keys: 5 coin  \xC2\xB7  Enter start / view  \xC2\xB7  arrows lean  \xC2\xB7  Up throttle  \xC2\xB7  Down brake  \xC2\xB7  Esc menu", "link.cfg",
      8, { NET_MODES("roms") } },
    { "cybsled", "Cyber Sled", "1993", "Cyber Sled", "CyberSled-LAN.exe",
      "Armed hover tanks hunt each other through walled arenas, steered with two sticks like a real tracked vehicle. Play alone against the computer, or link a left and a right cabinet and fight each other.",
      "Keys: 5 coin  \xC2\xB7  1 start  \xC2\xB7  arrows drive (Shift strafes)  \xC2\xB7  Ctrl fire  \xC2\xB7  Esc menu", "link.cfg",
      5, { M_NET_FULL("extracted"), M_NET_WIN("extracted"), M_TRY2("extracted"), M_PARTY2K("extracted"), M_PARTY2P("extracted") } },
    { "dirtdash", "Dirt Dash", "1995", "Dirt Dash", "DirtDash.exe",
      "Rally racing away from the tarmac: slide round the bends, take the jumps and beat the clock over rough ground. For one cabinet. The original project's build.",
      "Keys: 5 coin (2 per credit)  \xC2\xB7  arrows steer  \xC2\xB7  X gas  \xC2\xB7  Z brake  \xC2\xB7  Q / E shift  \xC2\xB7  C view  \xC2\xB7  Esc menu", NULL,
      2, { M_SOLO_FULL("roms"), M_SOLO_WIN("roms", "") } },
    { "downhill", "Downhill Bikers", "1997", "Downhill Bikers", "DownhillBikers.exe",
      "Mountain bike racing with real pedals: work hard on the flat, then brake and steer for your life on the way down. Up to 4 cabinets can link and race each other. Set the link up in the Esc menu, Network page.",
      "Keys: 5 coin  \xC2\xB7  1 start  \xC2\xB7  Up pedal  \xC2\xB7  Left / Right steer  \xC2\xB7  Z / X brakes  \xC2\xB7  Esc menu", "downhill.cfg",
      8, { S23_NET_MODES("DH_LINK", "23580") } },
    { "driveyes", "Driver's Eyes", "1990", "Driver's Eyes", "DriversEyes.exe",
      "Formula racing seen as a driver sees it, with the track ahead on the centre screen and the view to each side on two more. One PC runs all three screens, or the centre one alone.",
      "Keys: 5 coin (3 per credit)  \xC2\xB7  arrows steer, gas and brake  \xC2\xB7  A / Q gear up / down  \xC2\xB7  Ctrl green button  \xC2\xB7  Esc menu", NULL,
      4, { { "Three screens", "One copy of the game on each of three monitors (left, centre, right by where they sit). Sound from the centre.", true, 3,
             { { "extracted --fullscreen --screen left --link 2 --link-cabinets 3 --mute", "DE_DISPLAY=L" },      /* the centre last: it has */
               { "extracted --fullscreen --screen right --link 3 --link-cabinets 3 --mute", "DE_DISPLAY=R" },     /* the keyboard */
               { "extracted --fullscreen --screen centre --link 1 --link-cabinets 3", "DE_DISPLAY=C" } } },
           { "Centre screen only", "The middle screen alone, full screen: for a PC with one monitor.", true, 1, { { "extracted --fullscreen", NULL } } },
           M_SOLO_WIN("extracted", ""),
           { "Three screens on one monitor", "All three screens side by side on this monitor, one window each. Sound from the centre.", false, 3,
             { { "extracted --window --screen left --link 2 --link-cabinets 3 --mute", "DE_SPLIT=L" },
               { "extracted --window --screen right --link 3 --link-cabinets 3 --mute", "DE_SPLIT=R" },
               { "extracted --window --screen centre --link 1 --link-cabinets 3", "DE_SPLIT=C" } } } } },
    { "finfurl", "Final Furlong", "1997", "Final Furlong", "FinalFurlong-LAN.exe",
      "Horse racing on a rocking horse you actually ride: rock in rhythm to gallop, steer with the reins and save the whip for the finish. Up to 4 cabinets can link for one race. Set the link up in the Esc menu, Network page.",
      "Keys: 5 coin (2 per credit)  \xC2\xB7  tap Up in rhythm to ride  \xC2\xB7  Left / Right reins  \xC2\xB7  Z / X whips (Z starts)  \xC2\xB7  Esc menu", NULL,
      3, { { "Full screen", "The normal choice for a cabinet. It plays on its own.", true, 1, { { "--window --fullscreen", NULL } } },
           { "Window", "The same in a window.", false, 1, { { "--window", NULL } } },
           { "Test: 2 cabinets", "Opens 2 linked windows side by side. Controller 1 plays the left, controller 2 the right; the keyboard plays the window you click.", false, 2, {
               { "--window", "FF_LINK=1:2:23280;S23_CABINET_DIR=try-1;S23_WINPOS=1/2;S23_PAD=0" },
               { "--window", "FF_LINK=2:2:23280;S23_CABINET_DIR=try-2;S23_WINPOS=2/2;S23_PAD=1;S23_MUTE=1" } } } } },
    { "finfurl2", "Final Furlong 2", "1998", "Final Furlong 2", "FinalFurlong2-LAN.exe",
      "The second Final Furlong. Rock the saddle to gallop, pace your horse and time the final sprint. Up to 4 cabinets can link for one race. Set the link up in the Esc menu, Network page.",
      "Keys: 5 coin (2 per credit)  \xC2\xB7  1 enter  \xC2\xB7  hold Space to gallop (+ Up: flat out)  \xC2\xB7  G graph  \xC2\xB7  Left / Right reins  \xC2\xB7  Z / X whips  \xC2\xB7  Esc menu", "finfurl2.cfg",
      8, { S23_NET_MODES("F2_LINK", "23680") } },
    { "gunwars", "Gunmen Wars", "1998", "Gunmen Wars", "GunmenWars-LAN.exe",
      "Team shoot-outs seen through your own eyes: move, take aim and work together to beat the other side. Up to 3 cabinets can link, and the NamCam can put your own photo in the game (Esc menu, Options). Set the link up in the Esc menu, Network page.",
      "Controls: mouse turns  \xC2\xB7  left button fires  \xC2\xB7  right button decide  \xC2\xB7  W A S D move  \xC2\xB7  5 coin  \xC2\xB7  Esc menu (Options: NamCam webcam / photo)", NULL,
      5, { { "Full screen", "The normal choice for a cabinet. It plays on its own.", true, 1,
               { { "--window --fullscreen", NULL } } },
           { "Window", "The same, in a window. Useful while setting up or testing.", false, 1, { { "--window", NULL } } },
           { "Test: 2 cabinets", "Opens 2 linked windows side by side. Controller 1 plays the left, controller 2 the right; the keyboard and mouse play the window you click.", false, 2, {
               { "--window", "GW_LINK=1:2:23180;S23_CABINET_DIR=try-1;S23_WINPOS=1/2;S23_PAD=0" },
               { "--window", "GW_LINK=2:2:23180;S23_CABINET_DIR=try-2;S23_WINPOS=2/2;S23_PAD=1;S23_MUTE=1" } } },
           { "Party: 2 players, keyboard and controller", "Split screen on this PC: player 1 on the keyboard and mouse (left), player 2 on a controller (right). Connect the controller first.", false, 2, {
               { "--window", "GW_LINK=1:2:23180;S23_CABINET_DIR=try-1;S23_WINPOS=1/2;S23_PARTY=1;S23_PAD=none" },
               { "--window", "GW_LINK=2:2:23180;S23_CABINET_DIR=try-2;S23_WINPOS=2/2;S23_PARTY=1;S23_PAD=0;S23_MUTE=1" } } },
           { "Party: 2 players, 2 controllers", "Split screen on this PC, one controller each (controller 1 left, controller 2 right). Connect the controllers first.", false, 2, {
               { "--window", "GW_LINK=1:2:23180;S23_CABINET_DIR=try-1;S23_WINPOS=1/2;S23_PARTY=1;S23_PAD=0" },
               { "--window", "GW_LINK=2:2:23180;S23_CABINET_DIR=try-2;S23_WINPOS=2/2;S23_PARTY=1;S23_PAD=1;S23_MUTE=1" } } } } },
    { "motoxgo", "Motocross Go!", "1997", "Motocross Go", "MotocrossGo.exe",
      "Motocross on a ride-on bike, with mud, jumps and tight corners. Choose from three courses and two bikes. Up to 4 cabinets can link and race each other. Set the link up in the Esc menu, Network page.",
      "Keys: 5 coin (two a game)  \xC2\xB7  Enter start  \xC2\xB7  Left / Right lean  \xC2\xB7  Up / Down steer  \xC2\xB7  X throttle  \xC2\xB7  Z brake  \xC2\xB7  V view  \xC2\xB7  Esc menu", "motoxgo.cfg",
      8, { S23_NET_MODES("MX_LINK", "23380") } },
    { "panicprk", "Panic Park", "1998", "Panic Park", "PanicPark.exe",
      "A collection of quick, silly party games for two players side by side, each with a lever to shove the other out of the way. The first time, calibrate the levers once in the test menu (F2).",
      "Keys: 5 coin  \xC2\xB7  1 / 2 start  \xC2\xB7  Left / Right player 1  \xC2\xB7  A / D player 2  \xC2\xB7  Esc menu", NULL,
      2, { { "Full screen", "The normal choice for a cabinet.", true, 1, { { "--window --fullscreen", NULL } } },
           { "Window", "The same in a window.", false, 1, { { "--window", NULL } } } } },
    { "propcycl", "Prop Cycle", "1996", "Prop Cycle", "PropCycle.exe",
      "Pedal a flying bicycle through a strange world, steering between the rocks and popping balloons before time runs out. The harder you pedal, the higher you climb. For one cabinet. The original project's build.",
      "Keys: 5 coin  \xC2\xB7  Enter start  \xC2\xB7  arrows steer and lean  \xC2\xB7  Esc menu", NULL,
      2, { { "Full screen", "The normal choice for a cabinet.", true, 1, { { "--set window_mode=1", NULL } } },   /* this run only: */
           { "Window", "The same in a window.", false, 1, { { "--set window_mode=0", NULL } } } } },        /* its own menu setting is kept */
    { "rapidrvr", "Rapid River", "1997", "Rapid River", "RapidRiver.exe",
      "White-water rafting in an inflatable boat with a real paddle. Ride the rapids, steer round the rocks and choose your way down the river before time runs out, for one cabinet.",
      "Keys: 5 coin (2 per credit)  \xC2\xB7  1 start  \xC2\xB7  Up paddle  \xC2\xB7  Left / Right steer  \xC2\xB7  Esc menu", NULL,
      2, { { "Full screen", "The normal choice for a cabinet.", true, 1, { { "--window --fullscreen", NULL } } },
           { "Window", "The same in a window.", false, 1, { { "--window", NULL } } } } },
    { "raceon", "Race On!", "1998", "Race On", "RaceOn.exe",
      "Bumper-car racing where pushing the others aside is part of the plan, for one cabinet. The NamCam puts your own photo in the game, from a webcam or a picture file (Esc menu, Options).",
      "Keys: 5 coin  \xC2\xB7  1 enter  \xC2\xB7  Up gas  \xC2\xB7  Down brake  \xC2\xB7  Left / Right steer  \xC2\xB7  V view  \xC2\xB7  Esc menu", NULL,
      2, { { "Full screen", "The normal choice for a cabinet.", true, 1, { { "--window --fullscreen", NULL } } },
           { "Window", "The same in a window.", false, 1, { { "--window", NULL } } } } },
    { "raverace", "Rave Racer", "1995", "Rave Racer", "RaveRacer-LAN.exe",
      "The third Ridge Racer game in the arcades, and the last on System 22. It adds new city and mountain courses to the original roads, with the same long, sweeping drifts. Up to 4 cabinets can link and race each other.",
      "Keys: 5 coin  \xC2\xB7  1 start  \xC2\xB7  arrows steer  \xC2\xB7  X accelerate  \xC2\xB7  Z brake  \xC2\xB7  Esc menu", "link.cfg",
      8, { NET_MODES("roms") } },
    { "ridgerac", "Ridge Racer", "1993", "Ridge Racer", "RidgeRacer.exe",
      "The 1993 game that started it all, and one of the first arcade racers with fully textured 3D graphics. Throw the car sideways round the bends and chase the pack along the coast road, for one cabinet.",
      "Keys: 5 coin (two a game)  \xC2\xB7  arrows steer  \xC2\xB7  X gas  \xC2\xB7  Z brake  \xC2\xB7  A / S shift  \xC2\xB7  Esc menu", NULL,
      2, { { "Full screen", "The normal choice for a cabinet.", true, 1, { { "--window --fullscreen", NULL } } },
           { "Window", "The same in a window.", false, 1, { { "--window", NULL } } } } },
    { "ridgera2", "Ridge Racer 2", "1994", "Ridge Racer 2", "RidgeRacer2.exe",
      "Ridge Racer again, made for racing against other people: up to 4 cabinets can link. The first time each linked cabinet starts, it sets its own number; the link works from the next start.",
      "Keys: 5 coin (three a credit)  \xC2\xB7  X gas (also confirms)  \xC2\xB7  Z brake  \xC2\xB7  arrows steer  \xC2\xB7  A / S shift  \xC2\xB7  Esc menu", "link.cfg",
      8, { NET_MODES("roms") } },
    { "solvalou", "Solvalou", "1991", "Solvalou", "Solvalou.exe",
      "Xevious in 3D, seen from the cockpit. Fly the Solvalou low over the Nazca plains, with the Zapper for targets in the air and the Blaster for those on the ground, for one cabinet.",
      "Controls: arrows, pad or joystick fly (mouse optional)  \xC2\xB7  Ctrl or left button Zapper, also START  \xC2\xB7  Alt or right button Blaster  \xC2\xB7  5 coin  \xC2\xB7  F2 test menu  \xC2\xB7  Esc menu", NULL,
      2, { M_SOLO_FULL("extracted"), M_SOLO_WIN("extracted", "") } },
    { "starblad", "Starblade", "1991", "Starblade", "Starblade.exe",
      "Man the guns of a spaceship as it flies itself through huge battles, past asteroids and enemy fleets. A landmark of early 3D, for one cabinet and set to free play. For lamps, vibration and screen effects: Esc menu, Cabinet.",
      "Controls: mouse, stick or arrows aim  \xC2\xB7  left / right button (or Ctrl / Alt) fire  \xC2\xB7  middle button or 1 start  \xC2\xB7  F2 test menu (wheel moves)  \xC2\xB7  Esc menu", NULL,
      2, { M_SOLO_FULL("extracted"), M_SOLO_WIN("extracted", "") } },
    { "timecris", "Time Crisis", "1995", "Time Crisis", "TimeCrisis.exe",
      "The light-gun game that brought in the pedal: step on it to come out and shoot, let go to take cover and reload. Fight through the castle to rescue the president's daughter before the clock runs out. The original project's build.",
      "Controls: mouse or light gun aims and shoots  \xC2\xB7  right button or Z is the pedal  \xC2\xB7  5 coin (3 per credit)  \xC2\xB7  Esc menu", NULL,
      2, { M_SOLO_FULL("roms"), M_SOLO_WIN("roms", "") } },
    { "timecrs2", "Time Crisis II", "1997", "Time Crisis II", "TimeCrisis2-LAN.exe",
      "Two agents, two screens, two pedals. The left and right sides link, so two players go through the same fight from different angles and cover each other. One player can also play alone.",
      "Controls: mouse or light gun aims and shoots  \xC2\xB7  the pedal takes cover  \xC2\xB7  Esc menu", "tc2_link.cfg",
      8, {
        { "Left side (red player), full screen", "This PC is the left side of the twin cabinet. The normal choice for a cabinet.", true, 1,
            { { "--window --fullscreen", "TC2_SIDE=left" } } },
        { "Right side (blue player), full screen", "This PC is the right side of the twin cabinet. The normal choice for a cabinet.", true, 1,
            { { "--window --fullscreen", "TC2_SIDE=right" } } },
        { "Both sides on one PC, 2 monitors and 2 guns", "One PC runs the whole twin cabinet. The first gun to fire becomes the left player.", true, 2, {
            { "--window", "TC2_OWN_GUN=1;TC2_LINK=L:23021:127.0.0.1:23022;TC2_CABINET_DIR=screen-left;TC2_MONITOR=1" },
            { "--window", "TC2_OWN_GUN=1;TC2_LINK=R:23022:127.0.0.1:23021;TC2_CABINET_DIR=screen-right;TC2_MONITOR=2;S23_MUTE=1" } } },
        { "Left side (red player), window", "The left side, in a window.", false, 1, { { "--window", "TC2_SIDE=left" } } },
        { "Right side (blue player), window", "The right side, in a window.", false, 1, { { "--window", "TC2_SIDE=right" } } },
        { "Test: both sides", "Opens the left and right sides in 2 linked windows.", false, 2, {
            { "--window", "TC2_LINK=L:23011:127.0.0.1:23012;TC2_CABINET_DIR=try-left;TC2_WINPOS=left" },
            { "--window", "TC2_LINK=R:23012:127.0.0.1:23011;TC2_CABINET_DIR=try-right;TC2_WINPOS=right" } } },
        { "Party: 2 players, keyboard and controller", "Split screen on this PC: the red player on the mouse and keyboard (left), the blue player on a controller (right). Connect the controller first.", false, 2, {
            { "--window", "TC2_LINK=L:23031:127.0.0.1:23032;TC2_CABINET_DIR=party-left;S23_WINPOS=1/2;S23_PARTY=1;S23_PAD=none" },
            { "--window", "TC2_LINK=R:23032:127.0.0.1:23031;TC2_CABINET_DIR=party-right;S23_WINPOS=2/2;S23_PARTY=1;S23_PAD=0;S23_MUTE=1" } } },
        { "Party: 2 players, 2 controllers", "Split screen on this PC, one controller each: controller 1 the red player (left), controller 2 the blue (right). Connect the controllers first.", false, 2, {
            { "--window", "TC2_LINK=L:23031:127.0.0.1:23032;TC2_CABINET_DIR=party-left;S23_WINPOS=1/2;S23_PARTY=1;S23_PAD=0" },
            { "--window", "TC2_LINK=R:23032:127.0.0.1:23031;TC2_CABINET_DIR=party-right;S23_WINPOS=2/2;S23_PARTY=1;S23_PAD=1;S23_MUTE=1" } } } } },
    { "tokyowar", "Tokyo Wars", "1996", "Tokyo Wars", "TokyoWars-LAN.exe",
      "Team tank battles through the streets and parks of Tokyo. Use the buildings for cover and work with your own side to wipe out the other. Up to 4 cabinets can link.",
      "Keys: 5 coin  \xC2\xB7  1 start  \xC2\xB7  arrows drive  \xC2\xB7  Ctrl fire  \xC2\xB7  Esc menu", "link.cfg",
      8, { NET_MODES("roms") } },
    { "winrun", "Winning Run", "1988", "Winning Run", "WinningRun.exe",
      "Namco's first polygon racing game, from 1988, when a car you could see from every side was something new. A formula race against the clock and a field of rivals, for one cabinet.",
      "Keys: 5 coin  \xC2\xB7  1 start  \xC2\xB7  arrows steer, gas and brake  \xC2\xB7  A / Q shift up / down  \xC2\xB7  Esc menu", NULL,
      2, { M_SOLO_FULL("extracted"), M_SOLO_WIN("extracted", "") } },
    { "winrungp", "Winning Run Suzuka Grand Prix", "1989", "Winning Run Suzuka GP", "WinningRunSuzukaGP-LAN.exe",
      "The second Winning Run, from 1989, set on the Suzuka circuit in Japan. Formula racing on your own or with linked cabinets. Set the link up in the Esc menu, Network page.",
      "Keys: 5 coin  \xC2\xB7  1 start  \xC2\xB7  arrows steer, gas and brake  \xC2\xB7  A / Q shift up / down  \xC2\xB7  Esc menu", "link.cfg",
      4, { M_NET_FULL("extracted"), M_NET_WIN("extracted"), M_TRY2("extracted"), M_TRY4("extracted") } },
    { "winrun91", "Winning Run '91", "1991", "Winning Run 91", "WinningRun91-LAN.exe",
      "The last of the three Winning Run games, from 1991. Formula racing on your own or with linked cabinets. Set the link up in the Esc menu, Network page.",
      "Keys: 5 coin  \xC2\xB7  1 start  \xC2\xB7  arrows steer, gas and brake  \xC2\xB7  A / Q shift up / down  \xC2\xB7  Esc menu", "link.cfg",
      4, { M_NET_FULL("extracted"), M_NET_WIN("extracted"), M_TRY2("extracted"), M_TRY4("extracted") } },
};
#define NGAMES ((int)(sizeof games / sizeof *games))

/* ---- PATHS AND THE SETTINGS FILE ------------------------------------------------------------------------------------ */
static char base[MAX_PATH];                     /* the package folder (this program's), with a trailing backslash */
static FILE *log_file;
static void logm(const char *fmt, ...)
{
    if (!log_file) return;
#ifdef _WIN32
    SYSTEMTIME t; GetLocalTime(&t);
    fprintf(log_file, "%04d-%02d-%02d %02d:%02d:%02d  ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
#else
    const time_t now = time(NULL); char ts[32]; strftime(ts, sizeof ts, "%Y-%m-%d %H:%M:%S", localtime(&now));
    fprintf(log_file, "%s  ", ts);
#endif
    va_list a; va_start(a, fmt); vfprintf(log_file, fmt, a); va_end(a);
    fputc('\n', log_file); fflush(log_file);
}
/* the game list's second line: the hardware the game ran on */
static const char *board_text(const game_t *g)
{
    static const struct { const char *id, *text; } t[] = {
        { "aircomb", "System 21" }, { "cybsled", "System 21" }, { "solvalou", "System 21" }, { "starblad", "System 21" }, { "driveyes", "System 21" }, { "winrun", "System 21" }, { "winrungp", "System 21" }, { "winrun91", "System 21" }, { "acedrive", "System 22" }, { "victlap", "System 22" }, { "cybrcomm", "System 22" }, { "cybrcycc", "System 22" },
        { "raverace", "System 22" }, { "rapidrvr", "Gorgon" }, { "finfurl", "Gorgon" }, { "timecrs2", "System 23" }, { "crszone", "System 23" }, { "motoxgo", "System 23" }, { "aking", "Super System 23" }, { "500gp", "Super System 23" }, { "ridgerac", "System 22" }, { "ridgera2", "System 22" }, { "panicprk", "System 23" }, { "downhill", "System 23" },
        { "gunwars", "System 23 + GMEN" }, { "raceon", "Super System 23 + GMEN" }, { "finfurl2", "Super System 23 + GMEN" } };
    for (size_t i = 0; i < sizeof t / sizeof *t; i++) if (!strcmp(g->id, t[i].id)) return t[i].text;
    return "Super 22";
}
/* the game list's second line: link play, the twin cabinet or a single cabinet (no counts: Ace Driver 8 is not guaranteed) */
static const char *cabinets_text(const game_t *g)
{
    static const struct { const char *id, *text; } t[] = {
        { "acedrive", "Link play" }, { "victlap", "Link play" }, { "adillor", "Link play" }, { "cybrcomm", "Link play" },
        { "cybrcycc", "Link play" }, { "cybsled", "Link play" }, { "gunwars", "Link play" }, { "finfurl", "Link play" }, { "finfurl2", "Link play" }, { "alpinr2", "Link play" },
        { "ridgera2", "Link play" }, { "motoxgo", "Link play" }, { "500gp", "Link play" },
        { "raverace", "Link play" }, { "driveyes", "Three screens" }, { "timecrs2", "Twin cabinet" }, { "tokyowar", "Link play" }, { "winrungp", "Link play" }, { "winrun91", "Link play" } };
    for (size_t i = 0; i < sizeof t / sizeof *t; i++) if (!strcmp(g->id, t[i].id)) return t[i].text;
    return "Single cabinet";
}
static void game_dir(const game_t *g, char *out, size_t n) { snprintf(out, n, "%sgames" PS "%s", base, g->folder); }
/* the table's program name as it is on this system: "RaveRacer-LAN.exe" on Windows, "RaveRacer-LAN" on Linux and macOS */
static const char *exe_name(const game_t *g)
{
    static char b[128]; snprintf(b, sizeof b, "%s", g->exe);
    const size_t n = strlen(b), k = strlen(EXE_SUFFIX);
    if (k && n > k && !_stricmp(b + n - k, EXE_SUFFIX)) b[n - k] = 0;
    return b;
}
static void game_exe(const game_t *g, char *out, size_t n) { snprintf(out, n, "%sgames" PS "%s" PS "%s", base, g->folder, exe_name(g)); }
static bool file_exists(const char *p)
{
#ifdef _WIN32
    return GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES;
#else
    struct stat st; return stat(p, &st) == 0;
#endif
}

static struct { int auto_game, auto_mode, delay, restart, windowed, tests, link, tell_new, theme, covers; bool play_ways; bool all_sound; /* linked_sound=all */ bool no_tip; /* menu_reminder=off */ } S = { -1, 0, 10, 1, 0, 0, 0 };
/* LINK PLAY: a game started on its own (Full screen / Window / a TC2 side) is never linked; its "Link: " ways look for the other
 * cabinets. link=on|off is written into the game's link settings just before it starts. The Test / Party ways link by their own
 * command line and are not touched. */
static const char *link_file(const game_t *g) { return g->cfg ? g->cfg : !strcmp(g->id, "gunwars") ? "gunwars.cfg" : !strcmp(g->id, "finfurl") ? "finfurl.cfg" : NULL; }
/* THE LINK WAYS: every one-copy way of a game that links, again as "Link: ...". They go after the others, so the way numbers saved for
 * the automatic start stay as they were. */
static void add_link_ways(void)
{
    static char label[128][64]; int nl = 0;
    for (int gi = 0; gi < NGAMES; gi++) {
        game_t *g = &games[gi];
        if (!link_file(g)) continue;
        const int n = g->nmodes, cap = (int)(sizeof g->m / sizeof *g->m);
        for (int i = 0; i < n; i++) {
            if (g->m[i].n != 1 || g->nmodes >= cap || nl >= 128) continue;
            way_t w = g->m[i];
            snprintf(label[nl], sizeof label[nl], "Link: %s", w.label);
            w.label = label[nl++]; w.link = true;
            w.hint = "Looks for the other cabinets on the network, then plays linked (Start or S plays alone). Set up in Esc > Network.";
            g->m[g->nmodes++] = w;
        }
    }
}
/* a way to play the menu shows: the "Test: ..." ways (several linked windows on this PC) only with Settings > Test modes on */
static bool way_shown(const way_t *m) { return S.tests || strncmp(m->label, "Test: ", 6) != 0; }
static const int delays[] = { 5, 10, 20, 30, 60 };

/* PICTURE AND SOUND FOR ALL GAMES (Settings): each row "Each game's own" (0), or one value given to every game this launcher starts, for that run only
 * (ENG_SET, engine/eng_args.h): the games' own settings files are not touched, so 0 brings back what each had */
/* (the launcher's own colours: themes[] below) */
typedef struct { const char *key, *name, *hint; int n; const char *val[12], *label[12]; int sel; const char *none; } gfx_t;   /* none: what 0 is called, when not "Each game's own" */
static gfx_t gfx[] = {
    { "resolution", "Resolution", "How finely the 3D picture is drawn. This screen's own size is the sharpest; lower it if a game is slow.", 5,
      { "native", "640x480", "1280x960", "1920x1440", "2560x1920" }, { "This screen's own size", "640 x 480 (the arcade's)", "1280 x 960", "1920 x 1440", "2560 x 1920" }, 0 },
    { "widescreen", "Widescreen", "Fills a wide screen with more of the scene at the sides. Off keeps the arcade's 4:3 picture.", 2, { "1", "0" }, { "On", "Off (4:3)" }, 0 },
    { "frame_rate", "Frame rate", "Pictures drawn each second. The games always run at the arcade's speed.", 7,
      { "0", "60", "75", "90", "120", "144", "240" }, { "The screen's own", "60", "75", "90", "120", "144", "240" }, 0 },
    { "texture_filter", "3D texture filter", "Smooths the textures. Off is the arcade's sharp, blocky look.", 5,
      { "off", "bilinear", "sharp", "trilinear", "sharp-trilinear" }, { "Off (arcade)", "Bilinear", "Sharp", "Trilinear", "Sharp trilinear" }, 0 },
    { "tex2x", "Redrawn textures", "Draws the textures at twice their size with their stair-steps rounded off. In the System 23 games with the 3D texture filter off.", 1, { "1" }, { "On" }, 0, "Off (arcade)" },
    { "effects_filter", "Effects filter", "Smooths explosions, smoke and dust, in the games that have the choice.", 2, { "on", "off" }, { "Smooth", "Off (arcade)" }, 0 },
    { "screen_type", "Screen type", "Shows the picture as an arcade monitor or a projection cabinet did. Finer choices are on each game's Screen page.", 10,
      { "off", "arcade29", "arcade33", "arcade25", "flat", "worn", "rear", "rear_old", "front", "mirror" },
      { "Off (clean picture)", "29-inch monitor", "33-inch monitor", "25-inch monitor", "Flat monitor", "Worn monitor", "50-inch projection",
        "Worn projection", "Big-screen projector", "Mirror cabinet" }, 0 },
    { "menu_size", "Size of the menus in the games", "Automatic keeps the menus as large on a 4K screen as on a smaller one.", 6,
      { "auto", "100", "150", "200", "250", "300" }, { "Automatic", "100%", "150%", "200%", "250%", "300%" }, 0 },
    { "side_artwork", "Side artwork", "What fills the bars beside a 4:3 picture. Your own picture: a PNG with a see-through middle, bezels\\all.png beside this launcher, or one named as the game's folder.", 3, { "off", "pattern", "own" }, { "Off", "Pattern", "Your own picture" }, 0, NULL },
    { "cabinet_lights", "Cabinet lights", "The cabinet's own lamps as light round the picture, such as the leader lamp in the racing games.", 2, { "on", "off" }, { "On", "Off" }, 0, NULL },
    { "volume", "Volume", "One volume for every game. The buttons in a game's own menu still change it while you play.", 11,
      { "100", "90", "80", "70", "60", "50", "40", "30", "20", "10", "0" }, { "100%", "90%", "80%", "70%", "60%", "50%", "40%", "30%", "20%", "10%", "Mute" }, 0 },
    { "speakers", "Speakers", "5.1 puts the cabinet's front and rear speakers on their own, with a subwoofer channel. It needs a 5.1 sound output set up in the system.", 1, { "5.1" }, { "5.1: front, rear and subwoofer" }, 0, "Stereo" },
    { "level", "Same loudness in every game", "Some boards were much louder than others. On evens them out. Off leaves each game as its board had it.", 1, { "1" }, { "On" }, 0, "Off" },
    { "practice", "Time limit", "Off stops the clock in the games that race against one, to practise a course for as long as you like. Never in linked races, and no achievements while it is off.", 1, { "1" }, { "Off (practice)" }, 0, "On (as the arcade)" },
};
/* each game's level in percent with "Same loudness in every game" on, by its id (measured over 90 s of play; a game not listed: 100) */
static const struct { const char *id; int pct; } levels[] = {
    { "tokyowar", 115 }, { "raverace", 80 }, { "acedrive", 65 }, { "victlap", 25 }, { "timecrs2", 190 }, { "cybrcycc", 30 }, { "cybrcomm", 30 },
    { "adillor", 60 }, { "alpiner", 55 }, { "alpinr2", 55 }, { "alpines", 40 }, { "airco22", 25 }, { "aquajet", 35 }, { "cybsled", 75 },
    { "gunwars", 200 }, { "rapidrvr", 200 }, { "finfurl", 65 }, { "finfurl2", 175 }, { "aking", 200 }, { "motoxgo", 105 }, { "500gp", 200 },
    { "ridgerac", 70 }, { "ridgera2", 105 }, { "panicprk", 60 }, { "downhill", 75 }, { "raceon", 130 }, { "starblad", 65 }, { "solvalou", 145 },
    { "aircomb", 80 }, { "driveyes", 60 }, { "winrun", 65 }, { "winrungp", 65 }, { "winrun91", 40 }, { "crszone", 45 }, { "dirtdash", 105 },
    { "propcycl", 200 }, { "timecris", 100 },
};
#define NGFX ((int)(sizeof gfx / sizeof *gfx))
static int gfx_count(void) { int n = 0; for (int i = 0; i < NGFX; i++) n += gfx[i].sel != 0; return n; }
static void put_env(const char *k, const char *v);
static void tell_new(void);
static void gfx_env(int g, const way_t *way)                         /* just before game g starts */
{
    char b[512] = "", lv[16] = "", spk[8] = "", x2[2] = "", pr[2] = ""; for (int i = 0; i < NGFX; i++) if (gfx[i].sel && !strcmp(gfx[i].key, "level")) {
        for (int k = 0; k < (int)(sizeof levels / sizeof *levels); k++) if (!strcmp(levels[k].id, games[g].id)) snprintf(lv, sizeof lv, "%d", levels[k].pct);
    } else if (gfx[i].sel && !strcmp(gfx[i].key, "speakers")) snprintf(spk, sizeof spk, "5.1");
    else if (gfx[i].sel && !strcmp(gfx[i].key, "tex2x")) strcpy(x2, "1");
    else if (gfx[i].sel && !strcmp(gfx[i].key, "practice")) { if (!way->link && strncmp(way->label, "Test: ", 6) && !strstr(way->label, "Party") && !strstr(way->label, "party")) strcpy(pr, "1"); }
    else if (gfx[i].sel) snprintf(b + strlen(b), sizeof b - strlen(b), "%s%s=%s", *b ? "\n" : "", gfx[i].key, gfx[i].val[gfx[i].sel - 1]);
#ifdef _WIN32
    SetEnvironmentVariableA("ENG_SET", *b ? b : NULL);
#else
    if (*b) setenv("ENG_SET", b, 1); else unsetenv("ENG_SET");
#endif
    put_env("POLY_LEVEL", lv); put_env("POLY_SPEAKERS", spk); put_env("POLY_TEX2X", x2); put_env("POLY_PRACTICE", pr); put_env("POLY_MENU_TIP", S.no_tip ? "off" : "");
}
static char roms_dir[1024];                        /* the player's ROMs folder, UTF-8 ("" none): Settings > ROMs folder, or --roms */

/* FAVOURITES: they head the list, in the list's own order; then every other game. The launcher opens on the game last played */
static bool fav[NGAMES]; static int order[NGAMES], nfav, last_game = -1;      /* order: the list's rows, as games */
static void order_make(void) { int n = 0; for (int p = 0; p < 2; p++) { for (int i = 0; i < NGAMES; i++) if (fav[i] == !p) order[n++] = i; if (!p) nfav = n; } }
static int place(int g) { for (int i = 0; i < NGAMES; i++) if (order[i] == g) return i; return 0; }
static bool first_run;                             /* no launcher.cfg yet: the setup page opens first */
static void cfg_load(void)
{
    char p[MAX_PATH]; snprintf(p, sizeof p, "%slauncher.cfg", base);
    FILE *f = fopen(p, "r"); if (!f) { first_run = true; return; }
    char line[1200];
    while (fgets(line, sizeof line, f)) {
        char k[64], v[1024];
        if (line[0] == '#' || sscanf(line, " %63[^= ] = %1023[^\r\n]", k, v) != 2) continue;
        if (!strncmp(k, "all_", 4)) for (int i = 0; i < NGFX; i++) if (!strcmp(k + 4, gfx[i].key)) for (int j = 0; j < gfx[i].n; j++) if (!strcmp(v, gfx[i].val[j])) gfx[i].sel = j + 1;
        for (int i = 0; i < NGAMES; i++) {
            if (!strcmp(k, "last_played") && !strcmp(v, games[i].id)) last_game = i;
            if (!strcmp(k, "favourite") && !strcmp(v, games[i].id)) fav[i] = true;
        }
        if (!strcmp(k, "roms") && !*roms_dir) snprintf(roms_dir, sizeof roms_dir, "%s", v);
        if (!strcmp(k, "auto_start")) {
            S.auto_game = -1;
            char gid[64]; int m = 0;
            if (sscanf(v, "%63[^:]:%d", gid, &m) == 2)
                for (int i = 0; i < NGAMES; i++) if (!strcmp(games[i].id, gid) && m >= 0 && m < games[i].nmodes) { S.auto_game = i; S.auto_mode = m; }
        }
        else if (!strcmp(k, "auto_delay")) S.delay = atoi(v);
        else if (!strcmp(k, "if_closed")) S.restart = strcmp(v, "menu") != 0;
        else if (!strcmp(k, "play_opens")) S.play_ways = !strcmp(v, "ways");
        else if (!strcmp(k, "screen")) S.windowed = !strcmp(v, "window");
        else if (!strcmp(k, "test_modes")) S.tests = !strcmp(v, "on");
        else if (!strcmp(k, "linked_sound")) S.all_sound = !strcmp(v, "all");
        else if (!strcmp(k, "theme")) S.theme = atoi(v);
        else if (!strcmp(k, "game_pictures")) S.covers = !strcmp(v, "covers");
        else if (!strcmp(k, "menu_reminder")) S.no_tip = !strcmp(v, "off");
        else if (!strcmp(k, "tell_new_version")) S.tell_new = !strcmp(v, "on");
        else if (!strcmp(k, "link_play")) S.link = !strcmp(v, "on");
    }
    fclose(f);
    if (S.delay < 1) S.delay = 10;
    /* link_play=on, the one switch older versions had (no longer saved): an automatic start that linked goes on linking */
    if (S.link && S.auto_game >= 0) {
        const game_t *g = &games[S.auto_game]; const way_t *w = &g->m[S.auto_mode];
        if (w->n == 1 && !w->link)
            for (int i = 0; i < g->nmodes; i++) if (g->m[i].link && !strcmp(g->m[i].label + 6, w->label)) { S.auto_mode = i; break; }
    }
}
static void cfg_save(void)
{
    char p[MAX_PATH]; snprintf(p, sizeof p, "%slauncher.cfg", base);
    FILE *f = fopen(p, "w"); if (!f) return;
    fprintf(f, "# " APP_NAME " launcher settings (its Settings page edits this file)\n");
    fprintf(f, "# auto_start: the game and way to play started when Windows starts (<game>:<way>, see --list), or off\n");
    if (S.auto_game >= 0) fprintf(f, "auto_start=%s:%d\n", games[S.auto_game].id, S.auto_mode); else fprintf(f, "auto_start=off\n");
    fprintf(f, "# auto_delay: seconds of countdown first (a key or button gives the menu instead)\nauto_delay=%d\n", S.delay);
    fprintf(f, "# if_closed: restart = start the game again when it closes (automatic start), menu = come back to this menu\nif_closed=%s\n",
            S.restart ? "restart" : "menu");
    fprintf(f, "screen=%s\n", S.windowed ? "window" : "fullscreen");
    fprintf(f, "# play_opens: what Play in RecompLauncher opens: game, or ways = the game's ways to play (party, linked cabinets)\nplay_opens=%s\n", S.play_ways ? "ways" : "game");
    fprintf(f, "# test_modes: show the Test ways (several linked windows on this PC) in the menu\ntest_modes=%s\n", S.tests ? "on" : "off");
    fprintf(f, "# menu_reminder: the message at the start of a game that says how a controller opens its menu\nmenu_reminder=%s\n", S.no_tip ? "off" : "on");
    fprintf(f, "# linked_sound: several players on this PC: player1 = only player 1's game is heard, all = every player's\nlinked_sound=%s\n", S.all_sound ? "all" : "player1");
    fprintf(f, "# theme: the launcher's colours, 0 = as it always was; game_pictures: screenshots, or covers (your own covers/<Game>.png)\ntheme=%d\ngame_pictures=%s\n", S.theme, S.covers ? "covers" : "screenshots");
    fprintf(f, "# tell_new_version: on = ask GitHub once at start whether a newer version is out, and say so (nothing is downloaded)\ntell_new_version=%s\n", S.tell_new ? "on" : "off");
    if (*roms_dir) fprintf(f, "# roms: the folder with your MAME zips; the ones a game lacks are copied from there when it starts\nroms=%s\n", roms_dir);
    if (gfx_count()) fprintf(f, "# all_...: graphics settings given to every game started here (Settings > Picture and sound for all games)\n");
    if (last_game >= 0) fprintf(f, "last_played=%s\n", games[last_game].id);
    for (int i = 0; i < NGAMES; i++) if (fav[i]) fprintf(f, "favourite=%s\n", games[i].id);
    for (int i = 0; i < NGFX; i++) if (gfx[i].sel) fprintf(f, "all_%s=%s\n", gfx[i].key, gfx[i].val[gfx[i].sel - 1]);
    fclose(f);
}

#ifndef _WIN32
/* Linux: an XDG autostart entry (~/.config/autostart/polygonizer.desktop); macOS: a LaunchAgent (~/Library/LaunchAgents) */
static bool run_key_set(bool on)
{
    if (on && getenv("RECOMPLAUNCHER")) return false;      /* started by RecompLauncher: nothing is written outside the game's folder */
    const char *home = getenv("HOME"); if (!home) return false;
    char p[MAX_PATH];
#ifdef __APPLE__
    snprintf(p, sizeof p, "%s/Library/LaunchAgents", home); mkdir(p, 0755);
    snprintf(p, sizeof p, "%s/Library/LaunchAgents/org.polygonizer.launcher.plist", home);
#else
    const char *xdg = getenv("XDG_CONFIG_HOME");
    if (xdg && *xdg) snprintf(p, sizeof p, "%s/autostart", xdg); else { snprintf(p, sizeof p, "%s/.config", home); mkdir(p, 0755); snprintf(p, sizeof p, "%s/.config/autostart", home); }
    mkdir(p, 0755);
    strncat(p, "/polygonizer.desktop", sizeof p - strlen(p) - 1);
#endif
    bool ok;
    if (!on) ok = remove(p) == 0 || !file_exists(p);
    else {
        FILE *f = fopen(p, "w"); ok = f != NULL;
        if (f) {
#ifdef __APPLE__
            fprintf(f, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "
                       "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n<plist version=\"1.0\"><dict>\n"
                       "<key>Label</key><string>org.polygonizer.launcher</string>\n"
                       "<key>ProgramArguments</key><array><string>%s" APP_NAME "</string><string>--auto</string></array>\n"
                       "<key>RunAtLoad</key><true/>\n</dict></plist>\n", base);
#else
            fprintf(f, "[Desktop Entry]\nType=Application\nName=" APP_NAME "\nExec=\"%s" APP_NAME "\" --auto\nPath=%s\nX-GNOME-Autostart-enabled=true\n", base, base);
#endif
            ok = fclose(f) == 0;
        }
    }
    logm("start-up entry %s (%s): %s", on ? "set" : "removed", p, ok ? "ok" : "FAILED");
    return ok;
}
#else
/* Windows starts the launcher at sign-in when auto start is on: HKCU\Software\Microsoft\Windows\CurrentVersion\Run */
static bool run_key_set(bool on)
{
    if (on && getenv("RECOMPLAUNCHER")) return false;      /* started by RecompLauncher: nothing is written outside the game's folder */
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_SET_VALUE, &k) != ERROR_SUCCESS) return false;
    LONG r;
    if (on) {
        wchar_t exe[MAX_PATH], cmd[MAX_PATH + 32];
        GetModuleFileNameW(NULL, exe, MAX_PATH);
        swprintf(cmd, MAX_PATH + 32, L"\"%ls\" --auto", exe);
        r = RegSetValueExW(k, RUN_VALUE, 0, REG_SZ, (const BYTE *)cmd, (DWORD)((wcslen(cmd) + 1) * sizeof(wchar_t)));
    } else {
        r = RegDeleteValueW(k, RUN_VALUE);
        if (r == ERROR_FILE_NOT_FOUND) r = ERROR_SUCCESS;
    }
    if (r == ERROR_SUCCESS) for (int i = 0; i < 2; i++) RegDeleteValueW(k, run_value_old[i]);
    RegCloseKey(k);
    logm("Windows start-up entry %s: %s", on ? "set" : "removed", r == ERROR_SUCCESS ? "ok" : "FAILED");
    return r == ERROR_SUCCESS;
}
#endif

/* ---- THE GAMES' OWN SETTINGS FILES: one key across every game that has it (link lights, session recordings) ---------- */
static bool cfg_get(const char *path, const char *key, char *val, size_t n)
{
    FILE *f = fopen(path, "r"); if (!f) return false;
    char line[256]; bool found = false;
    while (fgets(line, sizeof line, f)) {
        char k[64], v[128];
        if (line[0] != '#' && sscanf(line, " %63[^= ] = %127s", k, v) == 2 && !strcmp(k, key)) { snprintf(val, n, "%s", v); found = true; }
    }
    fclose(f);
    return found;
}
static void cfg_set(const char *path, const char *key, const char *val)
{
    char buf[16384]; size_t len = 0; buf[0] = 0;
    FILE *f = fopen(path, "r");
    if (f) {
        char line[512];
        while (fgets(line, sizeof line, f)) {
            char k[64];
            if (line[0] != '#' && sscanf(line, " %63[^= ]", k) == 1 && !strcmp(k, key)) continue;   /* the old line goes */
            size_t l = strlen(line);
            if (len + l + 2 < sizeof buf) { memcpy(buf + len, line, l); len += l; if (line[l - 1] != '\n') buf[len++] = '\n'; buf[len] = 0; }
        }
        fclose(f);
    }
    f = fopen(path, "w"); if (!f) return;
    fputs(buf, f); fprintf(f, "%s=%s\n", key, val); fclose(f);
}
static void cfg_path(const game_t *g, char *out, size_t n) { snprintf(out, n, "%sgames" PS "%s" PS "%s", base, g->folder, g->cfg); }
/* lights: "off" or a corner (default bottom-left); lights_was remembers the corner while off. record: on / off (default) */
static bool all_on(const char *key, const char *dflt)
{
    for (int i = 0; i < NGAMES; i++) {
        if (!games[i].cfg) continue;
        char p[MAX_PATH], v[64]; cfg_path(&games[i], p, sizeof p);
        if (!file_exists(p)) continue;
        if (!cfg_get(p, key, v, sizeof v)) snprintf(v, sizeof v, "%s", dflt);
        if (strcmp(v, "off")) return true;
    }
    return false;
}
static void all_set(const char *key, bool on)
{
    for (int i = 0; i < NGAMES; i++) {
        if (!games[i].cfg) continue;
        char p[MAX_PATH]; cfg_path(&games[i], p, sizeof p);
        if (!strcmp(key, "lights")) {
            char was[64] = "bottom-left", now[64] = "bottom-left";
            cfg_get(p, "lights", now, sizeof now); cfg_get(p, "lights_was", was, sizeof was);
            if (on) { cfg_set(p, "lights", strcmp(was, "off") ? was : "bottom-left"); }
            else { if (strcmp(now, "off")) cfg_set(p, "lights_was", now); cfg_set(p, "lights", "off"); }
        } else cfg_set(p, key, on ? "on" : "off");
    }
    logm("%s %s for every game", key, on ? "on" : "off");
}

/* ---- STARTING A GAME, AND WATCHING IT -------------------------------------------------------------------------------- */
#ifdef _WIN32
static HANDLE procs[MAXCOPY]; static int nprocs;
#else
static pid_t procs[MAXCOPY]; static int nprocs;
#endif
static int run_game = -1, run_mode;
/* a way's arguments as run: a window way also says "not full screen" for this run (--set: engine/eng_args.h) -- a game whose own
 * settings remember full screen opened full screen from the Window button; its settings file is not changed */
static const char *way_args(const char *a)
{
    static char b[512];
    snprintf(b, sizeof b, "%s%s", a, strstr(a, "--window") && !strstr(a, "--fullscreen") ? " --set window_mode=0" : "");
    return b;
}
/* LINKED PLAYERS' SOUND: the ways with several players on one PC mute every copy but player 1's; "All players" takes that away. Not for one
 * game across three screens: the side screens would only repeat the middle one's sound */
static const char *unmuted(const copy_t *c, const char *t, const char *mute, char *b, size_t n)
{
    if (!t) return NULL;
    snprintf(b, n, "%s", t);
    char *p = S.all_sound && !strstr(c->args, "--screen ") && !(c->env && strstr(c->env, "RR_SCREEN=")) ? strstr(b, mute) : NULL;
    if (p) memmove(p, p + strlen(mute), strlen(p + strlen(mute)) + 1);
    return b;
}
static const char *copy_args(const copy_t *c) { static char b[512]; return way_args(unmuted(c, c->args, " --mute", b, sizeof b)); }
static const char *copy_env(const copy_t *c)  { static char b[512]; return unmuted(c, c->env, ";S23_MUTE=1", b, sizeof b); }
#ifndef _WIN32
/* Linux / macOS: each copy is a child process (fork + exec) in the game's folder, with the copy's own environment settings */
static bool launch(int gi, int mi)
{
    const game_t *g = &games[gi]; const way_t *m = &g->m[mi];
    char dir[MAX_PATH], exe[MAX_PATH];
    game_dir(g, dir, sizeof dir); game_exe(g, exe, sizeof exe);
    if (!file_exists(exe)) { logm("cannot start %s: %s is missing", g->name, exe); return false; }
    nprocs = 0;
    if (m->n == 1 && link_file(g)) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%sgames" PS "%s" PS "%s", base, g->folder, link_file(g));
        cfg_set(p, "link", m->link ? "on" : "off");
    }
    for (int c = 0; c < m->n; c++) {
        char args[512]; snprintf(args, sizeof args, "%s", copy_args(&m->c[c]));
        char *argv[32]; int argc = 0; argv[argc++] = exe;
        for (char *t = strtok(args, " "); t && argc < 31; t = strtok(NULL, " ")) argv[argc++] = t;
        argv[argc] = NULL;
        const pid_t pid = fork();
        if (pid == 0) {                                      /* the child */
            if (chdir(dir) != 0) _exit(127);
            if (m->n > 1) setenv("N22_ONE_PC", "1", 1);     /* copies on one PC: the games pace by timer, not vsync (engine/eng_vsync.h) */
            if (m->c[c].env) { char envs[512]; snprintf(envs, sizeof envs, "%s", copy_env(&m->c[c]));
                for (char *t = strtok(envs, ";"); t; t = strtok(NULL, ";")) { char *eq = strchr(t, '='); if (eq) { *eq = 0; setenv(t, eq + 1, 1); } } }
            execv(exe, argv);
            _exit(127);
        }
        if (pid < 0) { logm("cannot start %s", exe); continue; }
        procs[nprocs++] = pid;
        logm("started %s - %s: %s %s", g->name, m->label, exe, copy_args(&m->c[c]));
        if (c + 1 < m->n) SDL_Delay(300);
    }
    if (!nprocs) return false;
    run_game = gi; run_mode = mi;
    return true;
}
/* is any copy of this game's program running (ours, or one the game started itself)? Linux: /proc/<pid>/exe; macOS: proc_pidpath */
static bool game_running(int gi)
{
    char want[MAX_PATH], path[MAX_PATH]; game_exe(&games[gi], want, sizeof want);
    { char r[MAX_PATH]; if (realpath(want, r)) snprintf(want, sizeof want, "%s", r); }
#ifdef __APPLE__
    pid_t pids[4096]; const int n = proc_listallpids(pids, sizeof pids) ;
    for (int i = 0; i < n; i++) if (pids[i] > 0 && proc_pidpath(pids[i], path, sizeof path) > 0 && !strcmp(path, want)) return true;
#else
    DIR *d = opendir("/proc"); if (!d) return false;
    bool found = false;
    for (struct dirent *e; !found && (e = readdir(d)); ) {
        if (e->d_name[0] < '0' || e->d_name[0] > '9') continue;
        char l[64]; snprintf(l, sizeof l, "/proc/%s/exe", e->d_name);
        const ssize_t k = readlink(l, path, sizeof path - 1);
        if (k > 0) { path[k] = 0; if (!strcmp(path, want)) found = true; }
    }
    closedir(d);
    return found;
#endif
    return false;
}
static bool ours_running(void)
{
    bool any = false;
    for (int i = 0; i < nprocs; i++) if (procs[i] > 0) { if (waitpid(procs[i], NULL, WNOHANG) == 0) any = true; else procs[i] = 0; }
    return any;
}
#else
static bool launch(int gi, int mi)
{
    const game_t *g = &games[gi]; const way_t *m = &g->m[mi];
    char dir[MAX_PATH], exe[MAX_PATH];
    game_dir(g, dir, sizeof dir); game_exe(g, exe, sizeof exe);
    if (!file_exists(exe)) { logm("cannot start %s: %s is missing", g->name, exe); return false; }
    nprocs = 0;
    if (m->n == 1 && link_file(g)) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%sgames" PS "%s" PS "%s", base, g->folder, link_file(g));
        cfg_set(p, "link", m->link ? "on" : "off");
    }
    if (m->n > 1) SetEnvironmentVariableA("N22_ONE_PC", "1");   /* copies on one PC: the games pace by timer, not vsync (engine/eng_vsync.h) */
    for (int c = 0; c < m->n; c++) {
        char cmd[1024]; snprintf(cmd, sizeof cmd, "\"%s\" %s", exe, copy_args(&m->c[c]));
        char envs[512] = "";                       /* the copy's own settings: set for the child, cleared again after */
        if (m->c[c].env) snprintf(envs, sizeof envs, "%s", copy_env(&m->c[c]));
        for (char *t = strtok(envs, ";"); t; t = strtok(NULL, ";")) { char *eq = strchr(t, '='); if (eq) { *eq = 0; SetEnvironmentVariableA(t, eq + 1); *eq = '='; } }
        STARTUPINFOA si = { sizeof si }; PROCESS_INFORMATION pi;
        BOOL ok = CreateProcessA(NULL, cmd, NULL, NULL, FALSE, 0, NULL, dir, &si, &pi);
        if (m->c[c].env) { snprintf(envs, sizeof envs, "%s", copy_env(&m->c[c]));
            for (char *t = strtok(envs, ";"); t; t = strtok(NULL, ";")) { char *eq = strchr(t, '='); if (eq) { *eq = 0; SetEnvironmentVariableA(t, NULL); } } }
        if (!ok) { logm("cannot start %s (error %lu)", cmd, GetLastError()); continue; }
        CloseHandle(pi.hThread); procs[nprocs++] = pi.hProcess;
        logm("started %s - %s: %s", g->name, m->label, cmd);
        if (c + 1 < m->n) Sleep(300);
    }
    SetEnvironmentVariableA("N22_ONE_PC", NULL);
    if (!nprocs) return false;
    run_game = gi; run_mode = mi;
    return true;
}
/* is any copy of this game's program running (ours, or one the game started itself: the link's safety net restarts it)? */
static bool game_running(int gi)
{
    char want[MAX_PATH]; game_exe(&games[gi], want, sizeof want);
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32 pe = { sizeof pe }; bool found = false;
    for (BOOL ok = Process32First(snap, &pe); ok && !found; ok = Process32Next(snap, &pe)) {
        if (_stricmp(pe.szExeFile, games[gi].exe)) continue;
        HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
        if (!h) continue;
        char path[MAX_PATH]; DWORD n = MAX_PATH;
        if (QueryFullProcessImageNameA(h, 0, path, &n) && !_stricmp(path, want)) found = true;
        CloseHandle(h);
    }
    CloseHandle(snap);
    return found;
}
static bool ours_running(void)
{
    for (int i = 0; i < nprocs; i++) if (WaitForSingleObject(procs[i], 0) == WAIT_TIMEOUT) return true;
    return false;
}
/* the first visible window of a game we started: the launcher (still in front) hands it the focus before hiding -- hidden at once,
 * Windows gave the focus to whatever was behind it and the game's window opened behind */
static BOOL CALLBACK find_game_win(HWND h, LPARAM lp)
{
    DWORD pid; GetWindowThreadProcessId(h, &pid);
    if (!IsWindowVisible(h)) return TRUE;
    for (int i = 0; i < nprocs; i++) if (GetProcessId(procs[i]) == pid) { *(HWND *)lp = h; return FALSE; }
    return TRUE;
}
#endif
/* back in front when the game closes: the game had the focus and is gone, so Windows refuses SetForegroundWindow (the launcher
 * stayed behind) -- unless this process sent the last input: a tap of Alt, the usual way round the lock */
/* THE SCREEN. Full screen = a borderless window ONE PIXEL TALLER than the monitor: the monitor's signal is never changed, and a graphics
 * driver cannot take the screen over for itself (an OpenGL window of exactly the monitor's size can be shown past Windows' own
 * desktop, which made one monitor lose its picture). */
static SDL_Rect screen_at;                                                  /* the monitor the window was last fitted to */
static void screen_apply(SDL_Window *w)
{
    const int d = SDL_GetWindowDisplayIndex(w) > 0 ? SDL_GetWindowDisplayIndex(w) : 0;
    if (SDL_GetDisplayBounds(d, &screen_at) != 0) return;
    if (S.windowed) {
        SDL_SetWindowBordered(w, SDL_TRUE);
        SDL_SetWindowSize(w, screen_at.w * 3 / 4, screen_at.h * 3 / 4);
        SDL_SetWindowPosition(w, SDL_WINDOWPOS_CENTERED_DISPLAY(d), SDL_WINDOWPOS_CENTERED_DISPLAY(d));
    } else {
        SDL_RestoreWindow(w);
        SDL_SetWindowBordered(w, SDL_FALSE);
        SDL_SetWindowSize(w, screen_at.w, screen_at.h + 1);
        SDL_SetWindowPosition(w, screen_at.x, screen_at.y);
    }
}
/* full screen: fitted again when the monitor or its resolution has changed */
static void screen_follow(SDL_Window *w)
{
    SDL_Rect b;
    const int d = SDL_GetWindowDisplayIndex(w);
    if (S.windowed || d < 0 || SDL_GetDisplayBounds(d, &b) != 0 || !memcmp(&b, &screen_at, sizeof b)) return;
    logm("the screen is now %d x %d at %d,%d", b.w, b.h, b.x, b.y);
    screen_apply(w);
}
#ifndef _WIN32
static void screen_log(void)                         /* into launcher.log: each screen SDL sees */
{
    for (int d = 0; d < SDL_GetNumVideoDisplays(); d++) {
        SDL_DisplayMode dm; SDL_Rect b;
        if (SDL_GetCurrentDisplayMode(d, &dm) != 0 || SDL_GetDisplayBounds(d, &b) != 0) continue;
        logm("screen %d: %s, %dx%d at %d Hz, at %d,%d", d, SDL_GetDisplayName(d) ? SDL_GetDisplayName(d) : "?", dm.w, dm.h, dm.refresh_rate, b.x, b.y);
    }
}
static void take_focus(SDL_Window *w) { SDL_ShowWindow(w); SDL_RaiseWindow(w); }
static void forget_procs(void) { nprocs = 0; }
#else
/* into launcher.log: what a report of a display problem needs. "saved" = the mode Windows goes back to after a program changed it */
static void screen_log(void)
{
    DISPLAY_DEVICEA dev;
    for (DWORD i = 0; memset(&dev, 0, sizeof dev), dev.cb = sizeof dev, EnumDisplayDevicesA(NULL, i, &dev, 0); i++) {
        if (!(dev.StateFlags & DISPLAY_DEVICE_ATTACHED_TO_DESKTOP)) continue;
        DEVMODEA now, saved; DISPLAY_DEVICEA mon;
        memset(&now, 0, sizeof now); now.dmSize = sizeof now; memset(&saved, 0, sizeof saved); saved.dmSize = sizeof saved;
        memset(&mon, 0, sizeof mon); mon.cb = sizeof mon;
        EnumDisplaySettingsA(dev.DeviceName, ENUM_CURRENT_SETTINGS, &now);
        EnumDisplaySettingsA(dev.DeviceName, ENUM_REGISTRY_SETTINGS, &saved);
        EnumDisplayDevicesA(dev.DeviceName, 0, &mon, 0);
        logm("screen %s: %s (%.24s) on %s, %lux%lu at %lu Hz (saved: %lux%lu at %lu Hz)%s", dev.DeviceName, mon.DeviceString, mon.DeviceID, dev.DeviceString,
             now.dmPelsWidth, now.dmPelsHeight, now.dmDisplayFrequency, saved.dmPelsWidth, saved.dmPelsHeight, saved.dmDisplayFrequency,
             dev.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE ? ", the main screen" : "");
    }
}

static void take_focus(SDL_Window *w)
{
    SDL_ShowWindow(w); SDL_RaiseWindow(w);
    SDL_SysWMinfo i; SDL_VERSION(&i.version);
    if (!SDL_GetWindowWMInfo(w, &i)) return;
    HWND h = i.info.win.window;
    if (GetForegroundWindow() == h) return;
    keybd_event(VK_MENU, 0, 0, 0); keybd_event(VK_MENU, 0, KEYEVENTF_KEYUP, 0);
    SetForegroundWindow(h); BringWindowToTop(h);
}
static HWND game_window(void) { HWND h = NULL; EnumWindows(find_game_win, (LPARAM)&h); return h; }
static void forget_procs(void) { for (int i = 0; i < nprocs; i++) CloseHandle(procs[i]); nprocs = 0; }
#endif

#ifndef _WIN32
/* ---- LINUX / macOS: the .sh launchers (the .bat files' twins), this PC's addresses ------------------------------------ */
static void write_advanced(const char *dir)
{
    mkdir(dir, 0755);
    for (int gi = 0; gi < NGAMES; gi++) {
        const game_t *g = &games[gi];
        for (int mi = 0; mi < g->nmodes; mi++) {
            const way_t *m = &g->m[mi];
            if (m->link) continue;                        /* (a script cannot write the game's link setting) */
            char lab[128]; int n = 0;                     /* "PARTY: 2 players" -> "PARTY - 2 players" */
            for (const char *c = m->label; *c && n < (int)sizeof lab - 3; c++) {
                if (*c == ':') { lab[n++] = ' '; lab[n++] = '-'; }
                else if (!strchr("\\/*?\"<>|", *c)) lab[n++] = *c;
            }
            lab[n] = 0;
            char p[MAX_PATH]; snprintf(p, sizeof p, "%s/%s - %s.sh", dir, g->folder, lab);
            FILE *f = fopen(p, "w"); if (!f) continue;
            fprintf(f, "#!/bin/sh\n# %s - %s\n# %s\n# This does the same as the button in " APP_NAME ". (Written by \"" APP_NAME " --write-advanced\".)\n",
                    g->name, m->label, m->hint);
            fprintf(f, "cd \"$(dirname \"$0\")/../games/%s\" || exit 1\n", g->folder);
            if (m->n > 1) fprintf(f, "export N22_ONE_PC=1   # several copies on one PC: they pace by timer, not vsync\n");
            for (int c = 0; c < m->n; c++) {
                fprintf(f, "\n");
                char e[512] = ""; if (m->c[c].env) snprintf(e, sizeof e, "%s", copy_env(&m->c[c]));
                fprintf(f, "env");
                for (char *t = strtok(e, ";"); t; t = strtok(NULL, ";")) fprintf(f, " '%s'", t);
                fprintf(f, " \"./%s\" %s &\n", exe_name(g), copy_args(&m->c[c]));
                if (c + 1 < m->n) fprintf(f, "sleep 0.3\n");
            }
            fprintf(f, "wait\n");
            fclose(f);
            chmod(p, 0755);
        }
    }
    char p[MAX_PATH]; snprintf(p, sizeof p, "%s/About these files.txt", dir);
    FILE *f = fopen(p, "w");
    if (f) {
        fprintf(f, "ABOUT THESE FILES\n=================\n\nEach .sh file here starts one game in one way, exactly like the matching button in\n"
                   APP_NAME ". They are for desktop shortcuts, other front ends and scripts.\n\n"
                   "They are named  <game> - <way to play>.sh  and only work from this folder inside the\npackage (they find the games in ../games).\n\n"
                   "The launcher writes them again with:  ./" APP_NAME " --write-advanced <folder>\n");
        fclose(f);
    }
}
static int my_addresses(char out[][48], int max)
{
    struct ifaddrs *all; int n = 0;
    if (getifaddrs(&all) != 0) return 0;
    for (struct ifaddrs *a = all; a && n < max; a = a->ifa_next) {
        if (!a->ifa_addr || a->ifa_addr->sa_family != AF_INET || !(a->ifa_flags & IFF_UP) || (a->ifa_flags & IFF_LOOPBACK)) continue;
        const unsigned char *b = (const unsigned char *)&((struct sockaddr_in *)a->ifa_addr)->sin_addr;
        if (b[0] == 169 && b[1] == 254) continue;
        snprintf(out[n++], 48, "%u.%u.%u.%u (%.24s)", b[0], b[1], b[2], b[3], a->ifa_name);
    }
    freeifaddrs(all);
    return n;
}
#else
/* ---- WINDOWS: write the .bat launchers, this PC's addresses ---------------------------------------------------------- */
static void write_advanced(const char *dir)
{
    CreateDirectoryA(dir, NULL);
    for (int gi = 0; gi < NGAMES; gi++) {
        const game_t *g = &games[gi];
        for (int mi = 0; mi < g->nmodes; mi++) {
            const way_t *m = &g->m[mi];
            if (m->link) continue;                        /* (a .bat file cannot write the game's link setting) */
            char lab[128]; int n = 0;                     /* a file name: "PARTY: 2 players" -> "PARTY - 2 players" */
            for (const char *c = m->label; *c && n < (int)sizeof lab - 3; c++) {
                if (*c == ':') { lab[n++] = ' '; lab[n++] = '-'; }
                else if (!strchr("\\/*?\"<>|", *c)) lab[n++] = *c;
            }
            lab[n] = 0;
            char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\%s - %s.bat", dir, g->folder, lab);   /* (the folder: a name's ':' would make an NTFS stream) */
            FILE *f = fopen(p, "wb"); if (!f) continue;
            static const char rule[] = "rem ==========================================================================\r\n";
            fprintf(f, "@echo off\r\n%srem  %s - %s\r\nrem  %s\r\nrem\r\nrem  This does the same as the button in " APP_NAME ".exe.\r\n"
                       "rem  (Written by \"" APP_NAME ".exe --write-advanced\".)\r\n%s", rule, g->name, m->label, m->hint, rule);
            fprintf(f, "setlocal\r\ncd /d \"%%~dp0..\\games\\%s\"\r\n", g->folder);
            if (m->n > 1) fprintf(f, "rem Several copies on one PC: they pace by timer, not vsync (vsync favours the window in front)\r\nset \"N22_ONE_PC=1\"\r\n");
            for (int c = 0; c < m->n; c++) {
                if (m->n > 1) fprintf(f, "\r\nrem Window %d of %d\r\n", c + 1, m->n); else fprintf(f, "\r\n");
                if (m->c[c].env) { char e[512]; snprintf(e, sizeof e, "%s", copy_env(&m->c[c]));
                    for (char *t = strtok(e, ";"); t; t = strtok(NULL, ";")) fprintf(f, "set \"%s\"\r\n", t); }
                fprintf(f, "start \"\" \"%s\" %s\r\n", g->exe, copy_args(&m->c[c]));
                if (c + 1 < m->n) fprintf(f, "rem A short pause, so the windows open in order\r\nping -n 1 -w 300 127.0.0.1 >nul\r\n");
            }
            fclose(f);
        }
    }
    char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\About these files.txt", dir);
    FILE *f = fopen(p, "wb");
    if (f) {
        fprintf(f, "ABOUT THESE FILES\r\n=================\r\n\r\n"
                   "Each .bat file here starts one game in one way, exactly like the matching button in\r\n"
                   APP_NAME ".exe. They are for desktop shortcuts, other front ends and scripts.\r\n\r\n"
                   "They are named  <game> - <way to play>.bat  and only work from this folder inside the\r\n"
                   "package (they find the games in ..\\games).\r\n\r\n"
                   "The launcher writes them again with:  \"" APP_NAME ".exe\" --write-advanced <folder>\r\n");
        fclose(f);
    }
}
static int my_addresses(char out[][48], int max)
{
    ULONG sz = 16384; IP_ADAPTER_ADDRESSES *aa = malloc(sz); int n = 0;
    if (GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER, NULL, aa, &sz) == ERROR_BUFFER_OVERFLOW) {
        free(aa); aa = malloc(sz);
        if (GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER, NULL, aa, &sz) != NO_ERROR) { free(aa); return 0; }
    }
    for (IP_ADAPTER_ADDRESSES *a = aa; a && n < max; a = a->Next) {
        if (a->OperStatus != IfOperStatusUp || a->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
        for (IP_ADAPTER_UNICAST_ADDRESS *u = a->FirstUnicastAddress; u && n < max; u = u->Next) {
            const unsigned char *b = (const unsigned char *)&((struct sockaddr_in *)u->Address.lpSockaddr)->sin_addr;
            if (b[0] == 169 && b[1] == 254) continue;                    /* Windows' own address for an adapter with no network: not a LAN */
            char name[32]; WideCharToMultiByte(CP_UTF8, 0, a->FriendlyName, -1, name, sizeof name, NULL, NULL);
            snprintf(out[n++], 48, "%u.%u.%u.%u (%.24s)", b[0], b[1], b[2], b[3], name);
        }
    }
    free(aa);
    return n;
}
#endif

/* ---- DRAWING ----------------------------------------------------------------------------------------------------------- */
static struct nk_context *ctx;
static Uint64 seen_at;                             /* when to look whether the screen shows what is drawn (screen_seen) */
static struct nk_font *f_title, *f_big, *f_mid, *f_small;
static GLuint pics[NGAMES]; static int pic_w[NGAMES], pic_h[NGAMES];
static GLuint covs[NGAMES]; static int cov_w[NGAMES], cov_h[NGAMES], ncovs;   /* covers\<Game>.png: the player's own box art (Settings > Launcher look) */
static GLuint logos[NGAMES]; static int logo_w[NGAMES], logo_h[NGAMES];   /* games\<Game>\logo.bmp: the title logo, 32-bit with alpha */
/* THE LOOK (2026-11-16, an "unslop" polish pass, after unslop by Damir Sokolovsky, @heydamir, CC BY 4.0): a cabinet's service
 * menu -- one graphite ramp for every surface and three text roles, and the coin-door amber ONLY for what is chosen (the bar beside
 * the chosen game or setting, the chosen way to play) and the countdown's game. Hierarchy from size and colour, not weight; key
 * hints are keycaps. */
static struct nk_color C_DARK = { 15, 15, 16, 255 },   /* the deepest surface: the title and bottom bars */
                       C_BG = { 20, 20, 21, 255 },     /* the page */
                             C_PANEL = { 25, 25, 27, 255 },  /* a row, a button */
                             C_SEL = { 35, 35, 37, 255 },    /* the chosen / hovered row: one surface step up */
                             C_LINE = { 237, 237, 237, 20 }, /* a hairline: primary text at 8% */
                             C_TEXT = { 237, 237, 237, 255 }, C_SEC = { 161, 161, 166, 255 }, C_DIM = { 133, 133, 139, 255 },
                             C_AMBER = { 255, 176, 0, 255 };

/* THEMES (Settings > Launcher look): the surfaces and the one bright colour; the first is the launcher as it always was */
static const struct { const char *id, *name; struct nk_color dark, bg, panel, sel, bright; } themes[] = {
    { "amber",    "Amber",         { 15, 15, 16, 255 }, { 20, 20, 21, 255 }, { 25, 25, 27, 255 }, { 35, 35, 37, 255 }, { 255, 176, 0, 255 } },
    { "red",      "Racing red",    { 16, 13, 14, 255 }, { 22, 18, 19, 255 }, { 30, 23, 25, 255 }, { 43, 31, 34, 255 }, { 255, 92, 82, 255 } },
    { "blue",     "Night sky",     { 11, 14, 22, 255 }, { 15, 19, 30, 255 }, { 21, 27, 42, 255 }, { 30, 39, 60, 255 }, { 94, 178, 255, 255 } },
    { "green",    "Snow and pine", { 11, 17, 15, 255 }, { 15, 23, 20, 255 }, { 21, 32, 28, 255 }, { 30, 45, 40, 255 }, { 96, 214, 150, 255 } },
    { "contrast", "High contrast", { 0, 0, 0, 255 },    { 0, 0, 0, 255 },    { 24, 24, 24, 255 }, { 52, 52, 52, 255 }, { 255, 235, 60, 255 } },
};
#define NTHEMES ((int)(sizeof themes / sizeof *themes))
static void theme_apply(void)
{
    const int t = S.theme < 0 || S.theme >= NTHEMES ? 0 : S.theme, hc = !strcmp(themes[t].id, "contrast");
    C_DARK = themes[t].dark; C_BG = themes[t].bg; C_PANEL = themes[t].panel; C_SEL = themes[t].sel; C_AMBER = themes[t].bright;
    C_TEXT = hc ? nk_rgb(255, 255, 255) : nk_rgb(237, 237, 237); C_SEC = hc ? nk_rgb(225, 225, 225) : nk_rgb(161, 161, 166); C_DIM = hc ? nk_rgb(205, 205, 205) : nk_rgb(133, 133, 139);
}
/* a BMP into a texture (its alpha kept: SDL reads a 32-bit BMP's alpha mask); 0 = none */
static GLuint load_bmp(const char *p, int *w, int *h)      /* or a PNG, by its name */
{
    SDL_Surface *s = NULL; uint8_t *px = NULL; const size_t l = strlen(p);
    if (l > 4 && !SDL_strcasecmp(p + l - 4, ".png")) { const char *why; int a, b; px = png_load(p, 4096, &a, &b, &why); if (px) s = SDL_CreateRGBSurfaceWithFormatFrom(px, a, b, 32, a * 4, SDL_PIXELFORMAT_ABGR8888); else if (strcmp(why, "cannot open the file")) logm("%s: %s", p, why); }
    else s = SDL_LoadBMP(p);
    if (!s) { free(px); return 0; }
    SDL_Surface *r = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0); SDL_FreeSurface(s); free(px); if (!r) return 0;
    GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t);
    /* mipmaps: a logo / picture is drawn at a fraction of its size; plain GL_LINEAR skipped pixels (jagged, speckled logos) */
    glTexParameteri(GL_TEXTURE_2D, 0x8191 /* GL_GENERATE_MIPMAP (GL 1.4) */, GL_TRUE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, r->pitch / 4);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, r->w, r->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, r->pixels);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    *w = r->w; *h = r->h; SDL_FreeSurface(r);
    return t;
}
static void load_pictures(void)
{
    for (int i = 0; i < NGAMES; i++) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%sgames" PS "%s" PS "picture.bmp", base, games[i].folder);
        pics[i] = load_bmp(p, &pic_w[i], &pic_h[i]);
        snprintf(p, sizeof p, "%sgames" PS "%s" PS "logo.bmp", base, games[i].folder);
        logos[i] = load_bmp(p, &logo_w[i], &logo_h[i]);
        for (int e = 0; e < 2 && !covs[i]; e++) { snprintf(p, sizeof p, "%scovers" PS "%s.%s", base, games[i].folder, e ? "bmp" : "png"); covs[i] = load_bmp(p, &cov_w[i], &cov_h[i]); ncovs += covs[i] != 0; }
    }
}
static void fonts(float h)
{
    struct nk_font_atlas *atlas;
    nk_sdl_font_stash_begin(&atlas);
#ifdef _WIN32
    const char *reg = "C:\\Windows\\Fonts\\segoeui.ttf", *semi = "C:\\Windows\\Fonts\\seguisb.ttf";   /* Segoe UI 400 and 600 (no bold) */
#elif defined __APPLE__
    const char *reg = "/System/Library/Fonts/Supplemental/Arial.ttf", *semi = "/System/Library/Fonts/Supplemental/Arial Bold.ttf";
#else                                     /* DejaVu Sans: Debian / Ubuntu, Fedora, Arch */
    static const char *const regs[] = { "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf", "/usr/share/fonts/TTF/DejaVuSans.ttf" };
    static const char *const semis[] = { "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans-Bold.ttf", "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf" };
    const char *reg = regs[0], *semi = semis[0];
    for (int i = 0; i < 3; i++) if (file_exists(regs[i])) { reg = regs[i]; semi = semis[i]; break; }
#endif
    if (!file_exists(semi)) semi = reg;
    bool have = file_exists(reg);
    const float k = h / 1080.0f;
    if (have) {
        f_title = nk_font_atlas_add_from_file(atlas, semi, 44 * k, NULL);   /* the product name, the countdown */
        f_big = nk_font_atlas_add_from_file(atlas, reg, 32 * k, NULL);      /* game names, the Settings title */
        f_mid = nk_font_atlas_add_from_file(atlas, reg, 26 * k, NULL);
        f_small = nk_font_atlas_add_from_file(atlas, reg, 21 * k, NULL);
    } else {
        f_title = nk_font_atlas_add_default(atlas, 44 * k, NULL); f_big = nk_font_atlas_add_default(atlas, 32 * k, NULL);
        f_mid = nk_font_atlas_add_default(atlas, 26 * k, NULL); f_small = nk_font_atlas_add_default(atlas, 21 * k, NULL);
    }
    nk_sdl_font_stash_end();
    nk_style_set_font(ctx, &f_mid->handle);
}
static float tw(struct nk_font *f, const char *s) { return f->handle.width(f->handle.userdata, f->handle.height, s, (int)strlen(s)); }
static void text(struct nk_command_buffer *cb, struct nk_font *f, float x, float y, const char *s, struct nk_color c)
{
    nk_draw_text(cb, nk_rect(x, y, tw(f, s) + 4, f->handle.height + 4), s, (int)strlen(s), &f->handle, nk_rgba(0, 0, 0, 0), c);
}
static void text_c(struct nk_command_buffer *cb, struct nk_font *f, float cx, float y, const char *s, struct nk_color c) { text(cb, f, cx - tw(f, s) / 2, y, s, c); }
/* as many lines as it needs within w, broken at the spaces (a dot between two keys stays at the end of its line); cb NULL: measured only. Its height */
static float wrap(struct nk_command_buffer *cb, struct nk_font *f, float x, float y, float w, const char *s, struct nk_color c)
{
    const float lh = f->handle.height * 1.25f, y0 = y;
    while (*s) {
        size_t fit = 0, at = 0;
        for (;;) {                                       /* one word more, while it fits */
            size_t e = at + strspn(s + at, " "); e += strcspn(s + e, " ");
            const size_t sp = strspn(s + e, " "); if (!strncmp(s + e + sp, "\xC2\xB7", 2)) e += sp + 2;
            if (fit && f->handle.width(f->handle.userdata, f->handle.height, s, (int)e) > w) break;
            fit = at = e; if (!s[e]) break;
        }
        if (cb) nk_draw_text(cb, nk_rect(x, y, f->handle.width(f->handle.userdata, f->handle.height, s, (int)fit) + 4, f->handle.height + 4), s, (int)fit, &f->handle, nk_rgba(0, 0, 0, 0), c);
        y += lh; s += fit; s += strspn(s, " ");
    }
    return y - y0;
}
/* a one-sentence hint without its full stop (longer hints keep theirs) */
static const char *no_stop(const char *s)
{
    static char b[512]; snprintf(b, sizeof b, "%s", s);
    const size_t n = strlen(b);
    if (n && b[n - 1] == '.' && !strstr(b, ". ")) b[n - 1] = 0;
    return b;
}
/* KEYCAPS (the launcher's one signature detail): each key in a small raised cap with a hairline, then what it does. keys is
 * "Enter|A" (caps side by side); returns the x after the label. */
static float keyhint(struct nk_command_buffer *cb, float x, float y, float k, const char *keys, const char *label)
{
    char b[64]; snprintf(b, sizeof b, "%s", keys);
    const float h = 32 * k;
    for (char *t = strtok(b, "|"); t; t = strtok(NULL, "|")) {
        const float w = tw(f_small, t) + 16 * k;
        nk_fill_rect(cb, nk_rect(x, y, w, h), 6 * k, C_LINE);
        nk_fill_rect(cb, nk_rect(x + 1, y + 1, w - 2, h - 2), 5 * k, C_PANEL);
        text(cb, f_small, x + 8 * k, y + 3 * k, t, C_SEC);
        x += w + 4 * k;
    }
    text(cb, f_small, x + 4 * k, y + 3 * k, label, C_DIM);
    return x + 4 * k + tw(f_small, label) + 28 * k;
}

/* ---- THE SCREENS ------------------------------------------------------------------------------------------------------ */
enum { SC_MENU, SC_SETTINGS, SC_COUNTDOWN, SC_RUNNING, SC_RESTART, SC_QUIT, SC_ROMS };      /* SC_ROMS: a game cannot start, and exactly what it lacks */
static int screen = SC_MENU, sel_game, sel_mode, focus;     /* focus 0: the games, 1: the ways to play */
static int sel_set; static Uint64 count_until; static char message[160]; static Uint64 message_until;
static bool auto_session;                                   /* started by Windows (--auto): the watchdog's restart applies */
static bool want_quit;
enum { SET_ROMS, SET_GFX, SET_PADS, SET_TIP, SET_SCREEN, SET_NEW, SET_SETUP, SET_AUTO, SET_DELAY, SET_CLOSED, SET_SOUND, SET_LIGHTS, SET_ADDR, SET_TESTS, SET_RECORD, SET_N };
static bool gfx_page;                             /* Settings > Picture and sound for all games: its rows are gfx[] and Back */
static bool pad_page;                             /* Settings > Controllers: the two rows of engine/eng_stick.h, Back, and the sticks as they are now */
enum { PD_CENTRE, PD_ZONE, PD_WHEEL, PD_FORGET, PD_TEST, PD_BACK, PD_N };
static bool test_page; static int wheel_sel; static Uint64 test_hold;      /* the input test (its buttons only light up: Esc, or one held 2 s, leaves) */
#include "wheel_setup.h"
/* FIRST-TIME SETUP: the ROMs folder, a controller check and the screen type on one page. It opens by itself when nothing has been saved yet, and from Settings */
static bool setup_page; static char pad_seen[80];  /* pad_seen: the last button pressed, and on which controller */
static bool look_page;                             /* Settings > Launcher look */
static bool roms_page;                             /* Settings > ROMs folder */
enum { RP_DIR, RP_FIND, RP_AGAIN, RP_BACK, RP_N };
enum { LK_SCREEN, LK_THEME, LK_PICS, LK_BACK, LK_N };
enum { UP_ROMS, UP_PADS, UP_SCREEN, UP_DONE, UP_N };
static gfx_t *gfx_screen(void) { for (int i = 0; i < NGFX; i++) if (!strcmp(gfx[i].key, "screen_type")) return &gfx[i]; return gfx; }
#define SET_ROWS (roms_page ? RP_N : gfx_page ? NGFX + 1 : pad_page ? PD_N : setup_page ? UP_N : look_page ? LK_N : SET_N)

static void say(const char *m) { snprintf(message, sizeof message, "%s", m); message_until = SDL_GetTicks64() + 4000; }

/* the auto start choices: every way to play marked auto_ok, in order */
static int auto_next(int dir)
{
    int list[64][2], n = 0, cur = -1;
    list[n][0] = -1; list[n][1] = 0; n++;
    for (int g = 0; g < NGAMES; g++) for (int m = 0; m < games[g].nmodes; m++) if (games[g].m[m].auto_ok && n < 64) { list[n][0] = g; list[n][1] = m; n++; }
    for (int i = 0; i < n; i++) if (list[i][0] == S.auto_game && (S.auto_game < 0 || list[i][1] == S.auto_mode)) cur = i;
    if (cur < 0) cur = 0;
    cur = (cur + dir + n) % n;
    S.auto_game = list[cur][0]; S.auto_mode = list[cur][1];
    return cur;
}

static Uint64 run_since;                          /* when the game was started (the launcher waits for its window) */
/* THE PLAYER'S ROMS FOLDER: Settings > ROMs folder, a folder dropped on this window, or --roms=PATH (RecompLauncher's Easy Setup: the folder, or any one
 * zip in it). A game reads its zips from there (engine/rom_where.h): nothing is copied. Which ones: games\<Game>\roms\needed.txt,
 * one name a line (tools/make_arcade_kit.sh); "+" before a name: a companion set (an I/O board, a sound chip, a clone's parent). MAME keeps
 * its chips there, other collections inside the game's own zip: handed to the game when it is there, called missing only once the game says a chip is. They are looked for in its subfolders too, in any mix of capitals. Paths are UTF-8 */
#include "rom_finder.h"
typedef struct { char z[64], at[1024]; bool seven; } need_t;      /* at: where it is; seven: only as a .7z */
static need_t need[160]; static int nneed = -1, n7z, walked; static bool roms_seen;
static bool need_plus;                            /* the name being handed over has the "+" */
static void needs(const game_t *g, void (*fn)(const char *z, void *u), void *u)
{
    char p[MAX_PATH], z[128]; snprintf(p, sizeof p, "%sgames" PS "%s" PS "roms" PS "needed.txt", base, g->folder);
    FILE *l = fopen(p, "r"); if (!l) return;
    while (fgets(z, sizeof z, l)) { z[strcspn(z, "\r\n")] = 0; if (*z && strlen(z) < 64 && !strpbrk(z, "/\\:")) { need_plus = *z == '+'; fn(z + need_plus, u); } }
    fclose(l);
}
static need_t *need_of(const char *z) { for (int i = 0; i < nneed; i++) if (!_stricmp(need[i].z, z)) return &need[i]; return NULL; }
static void need_add(const char *z, void *u) { (void)u; if (!need_of(z) && nneed < 160) { snprintf(need[nneed].z, sizeof need[0].z, "%s", z); need[nneed].seven = false; need[nneed++].at[0] = 0; } }
static void rom_file(const char *dir, const char *name)
{
    const size_t n = strlen(name); char z[80]; need_t *w;
    if (n > 4 && n < 64 && !_stricmp(name + n - 4, ".zip") && (w = need_of(name)) != NULL && !w->at[0]) snprintf(w->at, sizeof w->at, "%s" PS "%s", dir, name);
    if (n > 3 && n < 64 && !_stricmp(name + n - 3, ".7z")) { snprintf(z, sizeof z, "%.*s.zip", (int)n - 3, name); if ((w = need_of(z)) != NULL) { w->seven = true; n7z++; } }
}
static void rom_walk(const char *dir, int deep)          /* this folder's own files first, then the folders in it */
{
    char sub[1024]; if (deep > 6 || walked > 200000) return;
#ifdef _WIN32
    wchar_t w[1100]; WIN32_FIND_DATAW d; char pat[1100], name[800]; snprintf(pat, sizeof pat, "%s\\*", dir); MultiByteToWideChar(CP_UTF8, 0, pat, -1, w, 1100);
    for (int pass = 0; pass < 2; pass++) {
        HANDLE h = FindFirstFileW(w, &d); if (h == INVALID_HANDLE_VALUE) return;
        do {
            const bool folder = d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY; if (folder != (pass == 1) || d.cFileName[0] == '.' || (d.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT && folder)) continue;
            WideCharToMultiByte(CP_UTF8, 0, d.cFileName, -1, name, sizeof name, NULL, NULL); walked++;
            if (!folder) rom_file(dir, name); else if ((size_t)snprintf(sub, sizeof sub, "%s\\%s", dir, name) < sizeof sub) rom_walk(sub, deep + 1);
        } while (FindNextFileW(h, &d));
        FindClose(h);
    }
#else
    for (int pass = 0; pass < 2; pass++) {
        DIR *h = opendir(dir); if (!h) return; struct dirent *e; struct stat st;
        while ((e = readdir(h)) != NULL) {
            if (e->d_name[0] == '.' || (size_t)snprintf(sub, sizeof sub, "%s/%s", dir, e->d_name) >= sizeof sub || lstat(sub, &st) != 0) continue;
            if (S_ISLNK(st.st_mode) && (stat(sub, &st) != 0 || S_ISDIR(st.st_mode))) continue;      /* (a linked zip counts; a linked folder could go round in circles) */
            if (S_ISDIR(st.st_mode) != (pass == 1)) continue;
            walked++; if (pass) rom_walk(sub, deep + 1); else rom_file(dir, e->d_name);
        }
        closedir(h);
    }
#endif
}
static bool dir_exists(const char *u)                   /* UTF-8 */
{
#ifdef _WIN32
    wchar_t w[1024]; MultiByteToWideChar(CP_UTF8, 0, u, -1, w, 1024); const DWORD a = GetFileAttributesW(w); return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
#else
    struct stat st; return stat(u, &st) == 0 && S_ISDIR(st.st_mode);
#endif
}
static const char *u8(const char *p)                   /* a path of this program's own (base), in UTF-8 */
{
#ifdef _WIN32
    static char o[1100]; wchar_t w[1024]; MultiByteToWideChar(CP_ACP, 0, p, -1, w, 1024); WideCharToMultiByte(CP_UTF8, 0, w, -1, o, sizeof o, NULL, NULL); return o;
#else
    return p;
#endif
}
static const char *found_dir(void) { static char d[1100]; if (!*d) snprintf(d, sizeof d, "%sfound-roms", u8(base)); return d; }
static void roms_scan(void)
{
    roms_seen = true; nneed = 0; n7z = walked = 0; for (int i = 0; i < NGAMES; i++) needs(&games[i], need_add, NULL);
    if (!nneed) return;
    rom_walk(found_dir(), 6);                            /* the ones put together here: always complete, so before a zip that may not be */
    if (*roms_dir) rom_walk(roms_dir, 0);
    int n = 0; for (int i = 0; i < nneed; i++) n += need[i].at[0] != 0;
    logm("ROMs folder %s: %d of the %d zips the games use, %d files looked at%s", roms_dir, n, nneed, walked, n7z ? " (some are .7z)" : "");
}
static bool finder_done;                                 /* this folder has been looked through by checksum (rom_finder.h) */
static void roms_set(const char *p)                      /* a folder, or a file in it */
{
    snprintf(roms_dir, sizeof roms_dir, "%s", p); size_t n = strlen(roms_dir);
    if (n > 3 && (!_stricmp(roms_dir + n - 4, ".zip") || !_stricmp(roms_dir + n - 3, ".7z"))) { while (n && roms_dir[n - 1] != '/' && roms_dir[n - 1] != '\\') n--; roms_dir[n] = 0; }
    while (n > 1 && (roms_dir[n - 1] == '/' || roms_dir[n - 1] == '\\') && roms_dir[n - 2] != ':') roms_dir[--n] = 0;
    roms_seen = false; finder_done = false;
}
/* has the game unpacked its ROMs already? (or were they put there loose): then it needs no zip. zips: any zip of the player's own in its roms folder */
static bool plain_rom(const char *n)
{
    const char *x = strrchr(n, '.'); return n[0] != '.' && _stricmp(n, "needed.txt") && !(x && (!_stricmp(x, ".zip") || !_stricmp(x, ".7z") || !_stricmp(x, ".nv") || !_stricmp(x, ".tmp") || !_stricmp(x, ".txt")));
}
static bool unpacked(const game_t *g, bool *zips)
{
    bool any = false; *zips = false;
    for (int k = 0; k < 2; k++) {
        char p[MAX_PATH + 8]; snprintf(p, sizeof p, "%sgames" PS "%s" PS "%s", base, g->folder, k ? "roms" : "extracted");
#ifdef _WIN32
        strcat(p, "\\*"); WIN32_FIND_DATAA d; HANDLE h = FindFirstFileA(p, &d); if (h == INVALID_HANDLE_VALUE) continue;
        do { const char *n = d.cFileName; if (!strcmp(n, ".") || !strcmp(n, "..")) continue;
#else
        DIR *h = opendir(p); struct dirent *e; if (!h) continue;
        while ((e = readdir(h)) != NULL) { const char *n = e->d_name; if (!strcmp(n, ".") || !strcmp(n, "..")) continue;
#endif
            any |= !k || plain_rom(n); const char *x = strrchr(n, '.'); *zips |= k && x && !_stricmp(x, ".zip");
#ifdef _WIN32
        } while (FindNextFileA(h, &d));
        FindClose(h);
#else
        }
        closedir(h);
#endif
    }
    return any;
}
/* WHAT A GAME LACKS, for the screen that says so (SC_ROMS) */
static struct { char z[64]; int st; } lack[8]; static int nlack, lack_game = -1, lack_mode, lack_btn; static char bad[64][48]; static int nbad; static char zips_env[8192];      /* st: 0 missing, 1 found, 2 only as .7z */
static bool game_said;                            /* the game itself has found chips missing: now a companion that is not there counts, if one of them belongs in it */
static int bad_in(const char *z);
static void lack_fn(const char *z, void *u)
{
    char p[MAX_PATH]; const game_t *g = u; if (nlack >= 8) return; snprintf(p, sizeof p, "%sgames" PS "%s" PS "roms" PS "%s", base, g->folder, z); const need_t *w = need_of(z);
    const bool here = file_exists(p), there = w && w->at[0]; if (need_plus && !here && !there && !(game_said && bad_in(z))) return;
    snprintf(lack[nlack].z, sizeof lack[0].z, "%s", z); lack[nlack++].st = here || there ? 1 : w && w->seven ? 2 : 0;
    if (there && strlen(zips_env) + strlen(w->at) + 2 < sizeof zips_env) { if (*zips_env) strcat(zips_env, "\n"); strcat(zips_env, w->at); }
}
static const char *lack_at(int i)                       /* where that zip is: the game's own roms folder, or the player's */
{
    static char p[1200]; snprintf(p, sizeof p, "%sgames" PS "%s" PS "roms" PS "%s", base, games[lack_game].folder, lack[i].z); const need_t *w = need_of(lack[i].z);
    return !file_exists(p) && w ? w->at : u8(p);
}
static int lacking(const game_t *g) { if (!roms_seen) roms_scan(); nlack = 0; zips_env[0] = 0; needs(g, lack_fn, (void *)g); int n = 0; for (int i = 0; i < nlack; i++) n += lack[i].st != 1; return n; }
static int roms_ready(int *of)                           /* how many games can play: unpacked before, or all their zips are there */
{
    int n = 0; *of = 0; bool z;
    for (int i = 0; i < NGAMES; i++) { const int l = lacking(&games[i]); if (nlack) { ++*of; n += !l || unpacked(&games[i], &z); } }
    return n;
}
static int only_game = -1;                         /* --game: straight into it, and away with it */
static void put_env(const char *k, const char *v)      /* v UTF-8, or "" for none */
{
#ifdef _WIN32
    wchar_t w[8192], kw[64]; MultiByteToWideChar(CP_UTF8, 0, k, -1, kw, 64); MultiByteToWideChar(CP_UTF8, 0, v, -1, w, 8192); SetEnvironmentVariableW(kw, *v ? w : NULL);
#else
    if (*v) setenv(k, v, 1); else unsetenv(k);
#endif
}
#define WAYS_ASKED "more_ways.txt"                    /* in the game's folder: its File > More ways to play was chosen (engine/eng_more_ways.h) */
#define REPORT "rom_problem.txt"                      /* in the game's folder: the chips it did not find */
static void report_path(const game_t *g, char *p, size_t n) { snprintf(p, n, "%sgames" PS "%s" PS REPORT, base, g->folder); }
static bool roms_ok(int gi, int mi)                     /* before a start: false = the screen is up instead */
{
    const game_t *g = &games[gi]; char p[MAX_PATH]; bool zips; report_path(g, p, sizeof p); remove(p); nbad = 0;
    const int l = lacking(g); put_env("N22_ROM_ZIPS", zips_env); put_env("N22_ROM_REPORT", nlack ? REPORT : "");
    if (!l || unpacked(g, &zips) || zips) return true;   /* (another zip in its folder: a set under another name -- the game looks, and says) */
    lack_game = gi; lack_mode = mi; lack_btn = 0; for (int i = 0; i < nlack; i++) if (lack[i].st != 1) logm("%s: %s is %s", g->name, lack[i].z, lack[i].st == 2 ? "there only as a .7z" : "missing");
    return false;
}
static int last_reported = -1;
static bool roms_reported(int gi, int mi)               /* after it closed: did it say something was missing? */
{
    char p[MAX_PATH], l[48]; report_path(&games[gi], p, sizeof p); FILE *f = fopen(p, "r"); if (!f) return false; nbad = 0;
    while (fgets(l, sizeof l, f)) { l[strcspn(l, "\r\n")] = 0; if (*l && nbad < 64) snprintf(bad[nbad++], sizeof bad[0], "%s", l); }
    fclose(f); remove(p); if (!nbad) return false;
    if (last_reported != gi) finder_done = false; last_reported = gi;      /* (once: its zip may lack what another file here has) */
    roms_seen = false; game_said = true; lacking(&games[gi]); game_said = false; lack_game = gi; lack_mode = mi; lack_btn = 0;
    char all[1400] = ""; for (int i = 0; i < nbad && strlen(all) + 50 < sizeof all; i++) { if (i) strcat(all, ", "); strcat(all, bad[i]); }
    logm("%s: %d ROM files missing: %s", games[gi].name, nbad, all); for (int i = 0; i < nlack; i++) logm("  %s: %s", lack[i].z, lack[i].st == 1 ? lack_at(i) : "not there"); return true;
}
/* THE FINDER (rom_finder.h): asked for by a new folder, "Look again", or a game that cannot start; what it put together is there when the folder is scanned again */
static bool finder_wait, finder_again, finder_pc;       /* wait: a game waits for it (SC_ROMS); again: the folder changed meanwhile; pc: "Find them for me" */
static const char *fz[8]; static char fz_[8][64]; static int nfz;
static void finder_need(const char *z, void *u) { (void)u; if (nfz < 8) { snprintf(fz_[nfz], sizeof fz_[0], "%s", z); fz[nfz] = fz_[nfz]; nfz++; } }
static bool finder_list(void) { char l[1200]; snprintf(l, sizeof l, "%sadvanced" PS "romlist.txt", u8(base)); if (rf_load(l)) return true; logm("no advanced" PS "romlist.txt: ROMs are found by name only"); return false; }
static void finder_go(void)
{
    if (SDL_AtomicGet(&RF.state) == 1) { SDL_AtomicSet(&RF.stop, 1); finder_again = true; return; }
    finder_done = true; if (!*roms_dir || !finder_list()) return;
    if (!roms_seen) roms_scan();
    rf_nj = 0; bool z;
    for (int g = 0; g < NGAMES; g++) {
        if (unpacked(&games[g], &z) && !(g == lack_game && finder_wait)) continue;
        nfz = 0; needs(&games[g], finder_need, NULL);
        for (int i = 0; i < nfz; i++) {
            const int s = rf_find_set(fz[i]); if (s < 0 || (i && strncmp(fz[i], "namco", 5))) continue;      /* (a parent set only lends its files) */
            int j = 0; while (j < rf_nj && rf_j[j].set != s) j++; if (j == rf_nj) { if (rf_nj >= RF_SETS) break; memset(&rf_j[j], 0, sizeof rf_j[j]); rf_j[j].set = s; rf_nj++; }
            for (int k = 0; k < nfz && rf_j[j].nz < 4; k++) { char p[1200]; const need_t *w = need_of(fz[k]); snprintf(p, sizeof p, "%sgames" PS "%s" PS "roms" PS "%s", base, games[g].folder, fz[k]);
                if (file_exists(p)) snprintf(rf_j[j].zips[rf_j[j].nz++], 1024, "%s", u8(p)); else if (w && w->at[0]) snprintf(rf_j[j].zips[rf_j[j].nz++], 1024, "%s", w->at); }
        }
    }
    if (rf_nj && rf_start(roms_dir, found_dir())) finder_done = false; else finder_wait = false;
}
static void finder_pc_go(void) { if (SDL_AtomicGet(&RF.state) == 1 || !finder_list()) return; finder_pc = true; snprintf(rf_skip, sizeof rf_skip, "%s", u8(base)); { const size_t n = strlen(rf_skip); if (n) rf_skip[n - 1] = 0; }
    SDL_AtomicSet(&RF.files, 0); SDL_AtomicSet(&RF.stop, 0); SDL_AtomicSet(&RF.state, 1); SDL_Thread *t = SDL_CreateThread(rf_pc_work, "rom search", NULL); if (t) SDL_DetachThread(t); else { SDL_AtomicSet(&RF.state, 0); finder_pc = false; } }
static const rf_job *finder_of(const game_t *g) { nfz = 0; needs(g, finder_need, NULL); const int s = nfz ? rf_find_set(fz[0]) : -1; for (int i = 0; s >= 0 && i < rf_nj; i++) if (rf_j[i].set == s) return &rf_j[i]; return NULL; }
static bool finder_made(const game_t *g)               /* did it put one of this game's zips together? */
{
    nfz = 0; needs(g, finder_need, NULL);
    for (int j = 0; j < rf_nj; j++) for (int i = 0; i < nfz; i++) if (rf_j[j].state == 2 && rf_find_set(fz[i]) == rf_j[j].set) return true;
    return false;
}
static int bad_in(const char *z)                       /* how many of the files the game missed belong in this zip */
{
    if (!rf_nc && !finder_list()) return 0; const int s = rf_find_set(z); int n = 0;
    for (int i = 0; s >= 0 && i < nbad; i++) for (int c = rf_set[s].first; c < rf_set[s].first + rf_set[s].n; c++) if (!strcmp(rf_c[c].name, bad[i])) { n++; break; }
    return n;
}
static bool finder_busy(void) { return SDL_AtomicGet(&RF.state) == 1; }
static void finder_text(char *b, size_t n) { snprintf(b, n, "%s: %d files so far", RF.now[0] ? RF.now : "Looking", SDL_AtomicGet(&RF.files)); }

static void roms_choose(void)                            /* Settings > ROMs folder: the system's own folder window */
{
    char p[1024] = "";
#ifdef _WIN32
    wchar_t w[MAX_PATH] = L""; CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    BROWSEINFOW bi = { 0 }; bi.hwndOwner = GetActiveWindow(); bi.lpszTitle = L"Choose the folder with your MAME ROM zips"; bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE | BIF_NONEWFOLDERBUTTON;
    LPITEMIDLIST id = SHBrowseForFolderW(&bi); if (id) { if (SHGetPathFromIDListW(id, w)) WideCharToMultiByte(CP_UTF8, 0, w, -1, p, sizeof p, NULL, NULL); CoTaskMemFree(id); }
#else
    FILE *f = popen("zenity --file-selection --directory --title='The folder with your MAME ROM zips' 2>/dev/null || kdialog --getexistingdirectory 2>/dev/null", "r");
    if (f) { if (fgets(p, sizeof p, f)) p[strcspn(p, "\r\n")] = 0; pclose(f); }
#endif
    if (*p) { roms_set(p); cfg_save(); finder_go(); }
}
static void fav_toggle(int g) { fav[g] = !fav[g]; order_make(); cfg_save(); char b[120]; snprintf(b, sizeof b, fav[g] ? "%s is a favourite" : "%s is no longer a favourite", games[g].name); say(b); }
static void start_mode(int g, int m, bool from_auto)
{
    if (!roms_ok(g, m)) { screen = SC_ROMS; if (*roms_dir && !finder_done) { finder_wait = true; finder_go(); } return; }
    gfx_env(g, &games[g].m[m]);
    { char p[MAX_PATH]; snprintf(p, sizeof p, "%sgames" PS "%s" PS WAYS_ASKED, base, games[g].folder); remove(p); put_env("N22_MORE_WAYS", only_game >= 0 && games[g].nmodes > 1 ? WAYS_ASKED : ""); }
    if (!launch(g, m)) { char b[160]; snprintf(b, sizeof b, "%s could not start. Check that games" PS "%s" PS "%s is there.", games[g].name, games[g].folder, exe_name(&games[g])); say(b); screen = SC_MENU; return; }
    if (last_game != g) { last_game = g; cfg_save(); }
    auto_session = from_auto;
    screen = SC_RUNNING; run_since = SDL_GetTicks64();
}

/* WHERE A GAME'S WAYS TO PLAY GO: kind 0 Play, 1 Test, 2 Party, 3 Link (-1 not shown), the column of each, and how tall the taller column is in
 * buttons and headings. Left: Play, then the Tests (or, without any, Link); right: Party, then Link. order: as the arrows go through them */
typedef struct { int kind[12], col[12], order[12], n; int btn[2], head[2]; } ways_t;
static void plan_ways(const game_t *g, ways_t *w)
{
    memset(w, 0, sizeof *w); int party = 0, test = 0, plain = 0, last[2] = { -1, -1 };
    for (int i = 0; i < g->nmodes; i++) {
        const char *l = g->m[i].label; w->kind[i] = !way_shown(&g->m[i]) ? -1 : g->m[i].link ? 3 : !strncmp(l, "Party: ", 7) ? 2 : !strncmp(l, "Test: ", 6) ? 1 : 0;
        party |= w->kind[i] == 2; test |= w->kind[i] == 1; plain += w->kind[i] == 0;
    }
    for (int i = 0; i < g->nmodes; i++) w->col[i] = w->kind[i] == 2 ? 1 : w->kind[i] == 3 ? !(party && !test && plain <= 3) : w->kind[i] == 1 ? !party : 0;
    for (int c = 0; c < 2; c++) for (int i = 0; i < g->nmodes; i++) if (w->kind[i] >= 0 && w->col[i] == c) { w->order[w->n++] = i; w->btn[c]++; if (w->kind[i] != last[c]) { w->head[c]++; last[c] = w->kind[i]; } }
}
static int way_step(const game_t *g, int from, int dx, int dy)    /* the button that way on the screen: up / down stay in the column, left / right change it; -1 = none there */
{
    ways_t w; plan_ways(g, &w); int c = w.col[from], at = 0, first;
    for (int i = 0; i < w.n && w.order[i] != from; i++) at += w.col[w.order[i]] == c;
    if (dx) { c += dx; if (c < 0 || c > 1 || !w.btn[c]) return -1; if (at >= w.btn[c]) at = w.btn[c] - 1; }
    at += dy; first = c ? w.btn[0] : 0;
    return at < 0 || at >= w.btn[c] ? -1 : w.order[first + at];
}
static void show_ways(int g)                      /* the menu, on this game's ways to play: the first party or linked one if it has any */
{
    ways_t w; plan_ways(&games[g], &w); screen = SC_MENU; sel_game = g; focus = 1; sel_mode = 0; logm("%s: its ways to play", games[g].name);
    for (int want = 2; want <= 3 && !sel_mode; want++) for (int i = 0; i < games[g].nmodes; i++) if (w.kind[i] == want) { sel_mode = i; break; }
}
/* each frame: has it finished? */
static void finder_poll(void)
{
    if (SDL_AtomicGet(&RF.state) != 2) return;
    SDL_AtomicSet(&RF.state, 0); roms_seen = false; char b[200];
    if (finder_pc) { finder_pc = false; if (rf_pc_n) { logm("the search of this PC: %d zips in %s", rf_pc_n, rf_pc); roms_set(rf_pc); cfg_save(); finder_go(); } else say("No ROM files for these games were found on this PC"); return; }
    if (finder_again) { finder_again = false; finder_go(); return; }
    finder_done = true; int made = 0; for (int i = 0; i < rf_nj; i++) { made += rf_j[i].state == 2; if (rf_j[i].state > 1) logm("%s: %s (%d of %d files missing)", rf_set[rf_j[i].set].name, rf_j[i].state == 2 ? "put together from what is in the ROMs folder" : "not complete", rf_j[i].miss, rf_set[rf_j[i].set].n); }
    logm("looked inside %d files", SDL_AtomicGet(&RF.files));
    if (finder_wait) { finder_wait = false; if (screen == SC_ROMS) { if (!nbad || finder_made(&games[lack_game])) start_mode(lack_game, lack_mode, false); return; } }
    int of; const int have = roms_ready(&of); snprintf(b, sizeof b, "%d of the %d games are ready to play", have, of); if (!roms_page && (made || screen == SC_SETTINGS)) say(b);
}
static void lack_act(int key)                      /* the missing-ROMs screen: its three buttons */
{
    if (key == SDLK_LEFT || key == SDLK_UP) lack_btn = (lack_btn + 2) % 3; else if (key == SDLK_RIGHT || key == SDLK_DOWN) lack_btn = (lack_btn + 1) % 3;
    else if (key == SDLK_ESCAPE || (key == SDLK_RETURN && lack_btn == 2)) { if (only_game >= 0) want_quit = true; screen = SC_MENU; }
    else if (key == SDLK_RETURN) { if (lack_btn == 0) { char was[1024]; snprintf(was, sizeof was, "%s", roms_dir); roms_choose(); if (!strcmp(was, roms_dir) && roms_seen) return; } else finder_done = false; roms_seen = false; start_mode(lack_game, lack_mode, false); }
}
static int bar = -1;                              /* the bottom bar's buttons with the keys / a pad: -1 none, 0 Settings (Games), 1 Quit */
static void act(int key, SDL_Window *win)        /* key: SDLK_UP/DOWN/LEFT/RIGHT/RETURN/ESCAPE (pads are mapped to these) */
{
    if (screen == SC_COUNTDOWN || screen == SC_RESTART) { screen = SC_MENU; logm("countdown stopped: the menu"); return; }
    if (screen == SC_ROMS) { lack_act(key); return; }
    if (bar >= 0 && (screen == SC_MENU || screen == SC_SETTINGS)) {   /* reached by Down past the last item; Up / Back return */
        if (key == SDLK_LEFT || key == SDLK_RIGHT) bar = key == SDLK_RIGHT;
        else if (key == SDLK_UP || key == SDLK_ESCAPE) bar = -1;
        else if (key == SDLK_RETURN) { screen = bar == 1 ? SC_QUIT : screen == SC_MENU ? SC_SETTINGS : SC_MENU; bar = -1; }
        return;
    }
    if (screen == SC_MENU) {
        const game_t *g = &games[sel_game];
        if (key == SDLK_f) { fav_toggle(sel_game); return; }
        if (focus == 0) {
            const int at = place(sel_game);
            if (key == SDLK_UP) { sel_game = order[(at + NGAMES - 1) % NGAMES]; sel_mode = 0; }
            else if (key == SDLK_DOWN) { if (at == NGAMES - 1) bar = 0; else { sel_game = order[at + 1]; sel_mode = 0; } }
            else if (key == SDLK_RIGHT || key == SDLK_RETURN) focus = 1;      /* (back on the button last chosen here) */
            else if (key == SDLK_ESCAPE) screen = SC_QUIT;
        } else {
            const int n = key == SDLK_UP ? way_step(g, sel_mode, 0, -1) : key == SDLK_DOWN ? way_step(g, sel_mode, 0, 1)
                        : key == SDLK_LEFT ? way_step(g, sel_mode, -1, 0) : key == SDLK_RIGHT ? way_step(g, sel_mode, 1, 0) : -1;
            if (n >= 0) sel_mode = n;
            else if (key == SDLK_DOWN) bar = 0;
            else if (key == SDLK_LEFT || key == SDLK_ESCAPE) focus = 0;
            else if (key == SDLK_RETURN) start_mode(sel_game, sel_mode, false);
        }
    } else if (screen == SC_SETTINGS) {
        const int d = key == SDLK_LEFT ? -1 : 1;
        if (key == SDLK_UP) sel_set = (sel_set + SET_ROWS - 1) % SET_ROWS;
        else if (key == SDLK_DOWN) { if (sel_set == SET_ROWS - 1) bar = 0; else sel_set++; }
        else if (key == SDLK_ESCAPE) { if (roms_page) { roms_page = false; sel_set = setup_page ? UP_ROMS : SET_ROMS; } else if (gfx_page) { gfx_page = false; sel_set = SET_GFX; } else if (pad_page) { pad_page = false; sel_set = setup_page ? UP_PADS : SET_PADS; } else if (look_page) { look_page = false; sel_set = SET_SCREEN; } else { if (setup_page) cfg_save(); setup_page = false; screen = SC_MENU; } }
        else if (roms_page) {
            if (key == SDLK_RETURN) { if (sel_set == RP_DIR) roms_choose(); else if (sel_set == RP_FIND) finder_pc_go(); else if (sel_set == RP_AGAIN) { roms_seen = false; finder_go(); } else { roms_page = false; sel_set = setup_page ? UP_ROMS : SET_ROMS; } }
        }
        else if (pad_page) {
            if (sel_set == PD_BACK) { if (key == SDLK_RETURN) { pad_page = false; sel_set = setup_page ? UP_PADS : SET_PADS; } }
            else if (sel_set == PD_WHEEL) { const int n = ws_ndev(); WS.done[0] = 0; if (!n) snprintf(WS.done, sizeof WS.done, "No wheel found"); else if (key == SDLK_RETURN) ws_begin(wheel_sel % n); else wheel_sel = (wheel_sel + n + d) % n; }
            else if (sel_set == PD_FORGET) { if (key == SDLK_RETURN && ws_n) ws_forget(); }
            else if (sel_set == PD_TEST) { if (key == SDLK_RETURN) { test_page = true; test_hold = 0; } }
            else eng_pad_change(sel_set, key == SDLK_LEFT ? -1 : key == SDLK_RIGHT ? 1 : 0);
        }
        else if (gfx_page) {
            if (sel_set == NGFX) { if (key == SDLK_RETURN) { gfx_page = false; sel_set = SET_GFX; } }
            else { gfx_t *x = &gfx[sel_set]; x->sel = (x->sel + d + x->n + 1) % (x->n + 1); cfg_save(); }
        }
        else if (setup_page) {
            if (sel_set == UP_ROMS && key == SDLK_RETURN) { roms_page = true; sel_set = 0; }
            else if (sel_set == UP_PADS && key == SDLK_RETURN) { pad_page = true; sel_set = 0; }
            else if (sel_set == UP_SCREEN) { gfx_t *x = gfx_screen(); x->sel = (x->sel + d + x->n + 1) % (x->n + 1); cfg_save(); }
            else if (sel_set == UP_DONE && key == SDLK_RETURN) { cfg_save(); setup_page = false; screen = SC_MENU; }
        }
        else if (look_page) {
            if (sel_set == LK_SCREEN) { S.windowed = !S.windowed; cfg_save(); screen_apply(win); }
            else if (sel_set == LK_THEME) { S.theme = (S.theme + (d ? d : 1) + NTHEMES) % NTHEMES; theme_apply(); cfg_save(); }
            else if (sel_set == LK_PICS) { S.covers = !S.covers; cfg_save(); }
            else if (key == SDLK_RETURN) { look_page = false; sel_set = SET_SCREEN; }
        }
        else if (key == SDLK_LEFT || key == SDLK_RIGHT || key == SDLK_RETURN) {
            switch (sel_set) {
            case SET_SETUP: setup_page = true; sel_set = 0; break;
            case SET_AUTO: auto_next(d); cfg_save(); run_key_set(S.auto_game >= 0); break;
            case SET_DELAY: { int i = 0; while (i < 4 && delays[i] != S.delay) i++; i = (i + d + 5) % 5; S.delay = delays[i]; cfg_save(); break; }
            case SET_CLOSED: S.restart = !S.restart; cfg_save(); break;
            case SET_TIP: S.no_tip = !S.no_tip; cfg_save(); break;
            case SET_SOUND: S.all_sound = !S.all_sound; cfg_save(); break;
            case SET_TESTS: S.tests = !S.tests; cfg_save(); if (!way_shown(&games[sel_game].m[sel_mode])) sel_mode = 0; break;
            case SET_SCREEN: look_page = true; sel_set = 0; break;
            case SET_GFX: gfx_page = true; sel_set = 0; break;
            case SET_PADS: pad_page = true; sel_set = 0; break;
            case SET_ROMS: roms_page = true; sel_set = 0; break;
            case SET_NEW: S.tell_new = !S.tell_new; cfg_save(); tell_new(); break;
            case SET_LIGHTS: all_set("lights", !all_on("lights", "bottom-left")); break;
            case SET_RECORD: all_set("record", !all_on("record", "off")); break;
            }
        }
    }
}

/* THE FLAIR (2026-12-07): small movements that belong to these games, all quiet enough to read past -- the Polygonizer mark (the
 * low-poly P of the icon, tools/make_icon.py) with a light glint crossing its facets, a polygon floor scrolling under the page as in
 * a 90s racer's attract mode, a monitor's scan crossing the chosen game's picture, and the amber of the chosen row breathing. */
static float g_t;                                               /* seconds since the launcher opened (one clock for every movement) */
static const struct { struct nk_color c; int n; float p[8]; } P_FACETS[] = {   /* the P on the icon's 160 grid: x 44..126, y 26..136 */
    { { 255, 209, 102, 255 }, 4, { 44, 26, 92, 26, 70, 52, 44, 58 } },
    { { 255, 176, 0, 255 }, 4, { 92, 26, 126, 60, 98, 60, 70, 52 } },
    { { 217, 127, 0, 255 }, 4, { 126, 60, 110, 96, 92, 78, 98, 60 } },
    { { 240, 154, 0, 255 }, 4, { 110, 96, 72, 102, 72, 78, 92, 78 } },
    { { 255, 176, 0, 255 }, 4, { 44, 58, 70, 52, 72, 78, 44, 98 } },
    { { 224, 138, 0, 255 }, 3, { 44, 98, 72, 78, 72, 102 } },
    { { 217, 127, 0, 255 }, 3, { 44, 98, 72, 102, 72, 136 } },
    { { 168, 92, 0, 255 }, 3, { 44, 98, 72, 136, 44, 136 } },
};
static struct nk_color mixc(struct nk_color a, struct nk_color b, float t)
{
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    return nk_rgba((nk_byte)(a.r + (b.r - a.r) * t), (nk_byte)(a.g + (b.g - a.g) * t), (nk_byte)(a.b + (b.b - a.b) * t), (nk_byte)(a.a + (b.a - a.a) * t));
}
/* the mark, h tall with its top-left at x, y; returns its width. Every 7 s a glint crosses it (left to right, under a second) */
static float draw_mark(struct nk_command_buffer *cb, float x, float y, float h)
{
    const float s = h / 110.0f, ph = fmodf(g_t, 7.0f) / 0.9f;     /* ph 0..1: the glint's way across; past 1, at rest */
    for (size_t i = 0; i < sizeof P_FACETS / sizeof P_FACETS[0]; i++) {
        float pts[8], cx = 0;
        for (int v = 0; v < P_FACETS[i].n; v++) { pts[2 * v] = x + (P_FACETS[i].p[2 * v] - 44) * s; pts[2 * v + 1] = y + (P_FACETS[i].p[2 * v + 1] - 26) * s; cx += P_FACETS[i].p[2 * v]; }
        cx = (cx / P_FACETS[i].n - 44) / 82.0f;                   /* the facet's place across the P, 0..1 */
        const float d = cx - (ph * 1.6f - 0.3f), glint = ph <= 1 ? expf(-d * d / 0.03f) * 0.55f : 0;
        nk_fill_polygon(cb, pts, P_FACETS[i].n, mixc(P_FACETS[i].c, nk_rgb(255, 250, 235), glint));
    }
    return 82 * s;
}
/* the floor: perspective lines from a vanishing point on the horizon, the cross lines coming slowly towards you */
static void draw_floor(struct nk_command_buffer *cb, float W, float yh, float yb, float k)
{
    const int rows = 9, cols = 26;
    const float f = fmodf(g_t * 0.22f, 1.0f), vx = W / 2;
    for (int i = 0; i < rows; i++) {
        const float p = (i + f) / rows, y = yh + (yb - yh) * p * p;  /* nearer = further apart, as a floor in perspective */
        nk_stroke_line(cb, 0, y, W, y, 1.0f * k, nk_rgba(C_AMBER.r, C_AMBER.g, C_AMBER.b, (nk_byte)(8 + 28 * p)));
    }
    for (int j = 0; j <= cols; j++) {
        const float xb = vx + (j - cols / 2.0f) * (W * 2.2f / cols);
        nk_stroke_line(cb, vx + (xb - vx) * 0.04f, yh, xb, yb, 1.0f * k, nk_rgba(C_AMBER.r, C_AMBER.g, C_AMBER.b, 20));
    }
    nk_fill_rect_multi_color(cb, nk_rect(0, yh, W, (yb - yh) * 0.35f), C_BG, C_BG, nk_rgba(C_BG.r, C_BG.g, C_BG.b, 0), nk_rgba(C_BG.r, C_BG.g, C_BG.b, 0));   /* fades into the distance */
}
/* a monitor's scan crossing a picture: a soft bright band moving down it for 1.5 s, every 6 s */
static void draw_scan(struct nk_command_buffer *cb, struct nk_rect r, float k)
{
    const float ph = fmodf(g_t + 2.0f, 6.0f) / 1.5f;
    if (ph > 1) return;
    const float bh = 46 * k, y = r.y - bh + (r.h + bh) * ph;
    const float y0 = y < r.y ? r.y : y, y1 = y + bh > r.y + r.h ? r.y + r.h : y + bh, mid = y + bh / 2;
    const struct nk_color clear = nk_rgba(255, 255, 255, 0), lit = nk_rgba(255, 255, 255, 22);
    if (mid > y0) nk_fill_rect_multi_color(cb, nk_rect(r.x, y0, r.w, (mid < y1 ? mid : y1) - y0), clear, clear, lit, lit);
    if (y1 > mid) nk_fill_rect_multi_color(cb, nk_rect(r.x, mid > y0 ? mid : y0, r.w, y1 - (mid > y0 ? mid : y0)), lit, lit, clear, clear);
}
/* the chosen row's amber, breathing a little (85% .. 100%) */
/* THE INPUT TEST: every device's axes and buttons as they are now */
static SDL_Joystick *test_js[4]; static int test_n = -1;
static void test_close(void) { for (int i = 0; i < 4; i++) if (test_js[i]) { SDL_JoystickClose(test_js[i]); test_js[i] = NULL; } test_n = -1; test_page = false; }
static void test_draw(struct nk_command_buffer *cb, float W, float H, float k, float pad, float top)
{
    if (test_n != SDL_NumJoysticks()) { for (int i = 0; i < 4; i++) if (test_js[i]) { SDL_JoystickClose(test_js[i]); test_js[i] = NULL; } test_n = SDL_NumJoysticks(); for (int i = 0; i < 4 && i < test_n; i++) test_js[i] = SDL_JoystickOpen(i); }
    const float cw = 420 * k; int n = 0; bool held = false; char b[160];
    for (int i = 0; i < 4; i++) {
        SDL_Joystick *j = test_js[i]; if (!j || !SDL_JoystickGetAttached(j)) continue;
        const float x = pad + n++ * (cw + 24 * k); float y = top + 64 * k; SDL_GameController *gc = SDL_GameControllerFromInstanceID(SDL_JoystickInstanceID(j));
        snprintf(b, sizeof b, "%s", SDL_JoystickName(j) ? SDL_JoystickName(j) : "Controller"); while (strlen(b) > 4 && tw(f_mid, b) > cw) { b[strlen(b) - 1] = 0; memcpy(b + strlen(b) - 3, "...", 3); }
        text(cb, f_mid, x, y, b, C_TEXT); y += 32 * k;
        text(cb, f_small, x, y, ws_find(i) >= 0 ? "Set up here, a controller in every game" : gc ? "A controller in every game" : "Not known: Settings > Controllers > Set up a wheel", C_DIM); y += 34 * k;
        static const char *const gn[6] = { "Steering / left stick", "Left stick up, down", "Right stick", "Right stick up, down", "Brake / left trigger", "Accelerator / right trigger" };
        const int na = gc ? 6 : SDL_min(SDL_JoystickNumAxes(j), 8);
        for (int a = 0; a < na; a++, y += 40 * k) {
            const int v = gc ? eng_pad_axis(gc, (SDL_GameControllerAxis)a) : SDL_JoystickGetAxis(j, a); const bool pedal = gc && a >= 4; const float f = v / 32767.0f, m = pedal ? x : x + cw / 2;
            if (gc) snprintf(b, sizeof b, "%s", gn[a]); else snprintf(b, sizeof b, "Axis %d", a + 1);
            text(cb, f_small, x, y, b, C_SEC); snprintf(b, sizeof b, pedal ? "%d%%" : "%+d%%", (int)(f * 100)); text(cb, f_small, x + cw - tw(f_small, b), y, b, C_SEC);
            const struct nk_rect r = nk_rect(x, y + 22 * k, cw, 8 * k); nk_fill_rect(cb, r, 4 * k, C_SEL); const float e = m + f * (pedal ? cw : cw / 2); nk_fill_rect(cb, nk_rect(e < m ? e : m, r.y, fabsf(e - m) + 2 * k, r.h), 4 * k, C_AMBER);
        }
        const int nb = SDL_min(SDL_JoystickNumButtons(j), 32); const float q = (cw - 7 * 6 * k) / 8;
        for (int z = 0; z < nb; z++) {
            const bool on = SDL_JoystickGetButton(j, z); held |= on; const struct nk_rect r = nk_rect(x + z % 8 * (q + 6 * k), y + z / 8 * 38 * k, q, 32 * k);
            nk_fill_rect(cb, r, 4 * k, on ? C_AMBER : C_PANEL); snprintf(b, sizeof b, "%d", z + 1); text_c(cb, f_small, r.x + r.w / 2, r.y + (r.h - f_small->handle.height) / 2, b, on ? C_DARK : C_DIM);
        }
        y += (nb + 7) / 8 * 38 * k + 4 * k;
        if (SDL_JoystickNumHats(j) > 0) { const Uint8 h = SDL_JoystickGetHat(j, 0); snprintf(b, sizeof b, "Direction pad: %s%s%s%s%s", h & 1 ? "up " : "", h & 4 ? "down " : "", h & 8 ? "left" : "", h & 2 ? "right" : "", h ? "" : "-"); text(cb, f_small, x, y, b, C_SEC); }
    }
    if (!n) text(cb, f_mid, pad, top + 64 * k, "No wheel or controller is connected.", C_SEC);
    int mx, my; const Uint32 mb = SDL_GetMouseState(&mx, &my); const float gy = H - 96 * k - 74 * k;
    snprintf(b, sizeof b, "Mouse or light gun: %d%% across, %d%% down%s%s%s", (int)(mx * 100 / (W > 1 ? W : 1)), (int)(my * 100 / (H > 1 ? H : 1)), mb & SDL_BUTTON_LMASK ? "   trigger (left)" : "", mb & SDL_BUTTON_RMASK ? "   right" : "", mb & SDL_BUTTON_MMASK ? "   middle" : "");
    text(cb, f_small, pad, gy, b, mb ? C_AMBER : C_SEC); text(cb, f_small, pad, gy + 28 * k, "Esc on the keyboard, or any one button held for two seconds, goes back.", C_DIM);
    nk_stroke_line(cb, mx - 14 * k, (float)my, mx + 14 * k, (float)my, 2 * k, C_AMBER); nk_stroke_line(cb, (float)mx, my - 14 * k, (float)mx, my + 14 * k, 2 * k, C_AMBER);
    const Uint64 t = SDL_GetTicks64(); if (!held) test_hold = t; else if (!test_hold) test_hold = t; else if (t - test_hold > 2000) test_close();
}
static struct nk_color amber_now(void) { return mixc(nk_rgb((int)(C_AMBER.r * 0.8f), (int)(C_AMBER.g * 0.8f), (int)(C_AMBER.b * 0.8f)), C_AMBER, 0.5f + 0.5f * sinf(g_t * 2.2f)); }

/* one frame of the current screen; mouse clicks act directly */
/* SMOOTH CHANGES: a value goes to where it should be in a few frames (the same speed at any frame rate) */
static float g_dt; static bool still;                  /* still: pictures for checking (--shot): everything where it ends */
static float glide(float *v, float to, float speed) { const float d = to - *v; if (still || fabsf(d) < 0.3f) *v = to; else *v += d * (1 - expf(-g_dt * speed)); return *v; }
static struct nk_color fade(struct nk_color c, float a) { c.a = (nk_byte)(c.a * (a < 0 ? 0 : a > 1 ? 1 : a)); return c; }
static int fade_from = -1; static float fade_at = -1;  /* --shot ... : the change from that game, so far along (a test) */
/* a picture filling the box, its edges cut where its shape differs: every one the same size */
static void picture(struct nk_command_buffer *cb, int g, struct nk_rect b, float a)
{
    if (a <= 0) return;
    if (S.covers && covs[g]) {                                               /* box art: whole, not cut to the frame */
        nk_fill_rect(cb, b, 0, fade(C_DARK, a)); const float q = b.w / cov_w[g] < b.h / cov_h[g] ? b.w / cov_w[g] : b.h / cov_h[g]; struct nk_image im = nk_image_id((int)covs[g]);
        nk_draw_image(cb, nk_rect(b.x + (b.w - q * cov_w[g]) / 2, b.y + (b.h - q * cov_h[g]) / 2, q * cov_w[g], q * cov_h[g]), &im, fade(nk_rgb(255, 255, 255), a)); return;
    }
    if (!pics[g]) { nk_fill_rect(cb, b, 0, fade(C_DARK, a)); text_c(cb, f_mid, b.x + b.w / 2, b.y + b.h / 2 - 14, "(no picture)", fade(C_DIM, a)); return; }
    float w = (float)pic_w[g], h = (float)pic_h[g], cw = w, ch = h; if (w * b.h > h * b.w) cw = h * b.w / b.h; else ch = w * b.h / b.w;
    struct nk_image im = nk_subimage_id((int)pics[g], (nk_ushort)pic_w[g], (nk_ushort)pic_h[g], nk_rect((w - cw) / 2, (h - ch) / 2, cw, ch));
    nk_draw_image(cb, b, &im, fade(nk_rgb(255, 255, 255), a));
}
static void logo(struct nk_command_buffer *cb, int g, struct nk_rect b, float a)      /* (one canvas for all, 1500 x 1000: launcher/tools/even_logos.py) */
{
    if (a <= 0 || !logos[g]) return;
    const float asp = (float)logo_w[g] / logo_h[g]; float w = b.w, h = b.w / asp; if (h > b.h) { h = b.h; w = h * asp; }
    struct nk_image im = nk_image_id((int)logos[g]); nk_draw_image(cb, nk_rect(b.x + (b.w - w) / 2, b.y + (b.h - h) / 2, w, h), &im, fade(nk_rgb(255, 255, 255), a));
}
/* the version on the title bar; a test copy can say so in a version-note.txt beside the launcher (a release has none) */
/* TELL ME ABOUT NEW VERSIONS (Settings, off until asked for): once a start, on a thread of its own, GitHub is asked for the newest release's number. A newer
 * one is named under this version's; nothing is downloaded and nothing about this PC is sent. No answer (no internet) = nothing is shown. */
static char new_version[24];
static bool newer(const char *tag)                    /* "v0.19.0" against this version */
{
    int a[3] = { 0 }, b[3] = { 0 }; if (sscanf(tag + (*tag == 'v'), "%d.%d.%d", &a[0], &a[1], &a[2]) != 3) return false;
    sscanf(POLYGONIZER_VERSION_STR, "%d.%d.%d", &b[0], &b[1], &b[2]);
    for (int i = 0; i < 3; i++) if (a[i] != b[i]) return a[i] > b[i];
    return false;
}
static void latest(char *b, int n)                    /* the first part of GitHub's answer ("" = none) */
{
    int got = 0; b[0] = 0;
#ifdef _WIN32
    HINTERNET s = WinHttpOpen(L"Polygonizer", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, NULL, NULL, 0), c = s ? WinHttpConnect(s, L"api.github.com", INTERNET_DEFAULT_HTTPS_PORT, 0) : NULL;
    HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", L"/repos/LuKa-86/polygonizer-arcade-lan/releases/latest", NULL, NULL, NULL, WINHTTP_FLAG_SECURE) : NULL;
    if (r && WinHttpSetTimeouts(r, 8000, 8000, 8000, 8000) && WinHttpSendRequest(r, NULL, 0, NULL, 0, 0, 0) && WinHttpReceiveResponse(r, NULL))
        for (DWORD k; got < n - 1 && WinHttpReadData(r, b + got, (DWORD)(n - 1 - got), &k) && k; ) got += (int)k;
    if (r) WinHttpCloseHandle(r);
    if (c) WinHttpCloseHandle(c);
    if (s) WinHttpCloseHandle(s);
#else
    FILE *f = popen("curl -s -m 10 -A Polygonizer https://api.github.com/repos/LuKa-86/polygonizer-arcade-lan/releases/latest 2>/dev/null", "r");
    if (f) { got = (int)fread(b, 1, (size_t)n - 1, f); pclose(f); }
#endif
    b[got] = 0;
}
static int SDLCALL ask_new(void *u)
{
    static char b[8192]; (void)u; latest(b, sizeof b);
    char tag[24], *t = strstr(b, "\"tag_name\""); if (t && (t = strchr(t + 10, '"')) && sscanf(t, "\"%23[v0-9.]\"", tag) == 1 && newer(tag)) snprintf(new_version, sizeof new_version, "%s", tag + (*tag == 'v'));
    return 0;
}
static void tell_new(void) { static bool asked; if (S.tell_new && !asked) { asked = true; SDL_DetachThread(SDL_CreateThread(ask_new, "new version", NULL)); } }
static const char *version_text(void)
{
    static char v[96]; if (v[0]) return v;
    snprintf(v, sizeof v, "Version %s", POLYGONIZER_VERSION_STR);
    char note[48] = "", path[1200]; snprintf(path, sizeof path, "%sversion-note.txt", base); FILE *f = fopen(path, "r");
    if (f) { if (fgets(note, sizeof note, f)) note[strcspn(note, "\r\n")] = 0; fclose(f); }
    if (note[0]) snprintf(v + strlen(v), sizeof v - strlen(v), ", %s", note);
    return v;
}

static void draw_star(struct nk_command_buffer *cb, float cx, float cy, float r, struct nk_color line, struct nk_color fill)      /* five points: the line's colour, and the inside */
{
    for (int pass = 0; pass < 2; pass++) {
        const float q = pass ? r * 0.76f : r; float p[10][2];
        for (int i = 0; i < 10; i++) { const float a = (float)i * 0.62831853f - 1.57079633f, l = i & 1 ? q * 0.42f : q; p[i][0] = cx + l * cosf(a); p[i][1] = cy + l * sinf(a); }
        const struct nk_color c = pass ? fill : line; float in5[10];
        for (int i = 0; i < 5; i++) { nk_fill_triangle(cb, p[(2 * i + 9) % 10][0], p[(2 * i + 9) % 10][1], p[2 * i][0], p[2 * i][1], p[2 * i + 1][0], p[2 * i + 1][1], c); in5[2 * i] = p[2 * i + 1][0]; in5[2 * i + 1] = p[2 * i + 1][1]; }
        nk_fill_polygon(cb, in5, 5, c);
    }
}
static void draw(int W, int H, SDL_Window *win)
{
    { const float now = SDL_GetTicks64() / 1000.0f; g_dt = now - g_t; if (g_dt < 0 || g_dt > 0.1f) g_dt = 0.1f; g_t = now; }
    const float k = H / 1080.0f, pad = 40 * k;
    if (!nk_begin(ctx, "launcher", nk_rect(0, 0, (float)W, (float)H), NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_BACKGROUND)) { nk_end(ctx); return; }
    struct nk_command_buffer *cb = nk_window_get_canvas(ctx);
    const struct nk_input *in = &ctx->input;
    nk_fill_rect(cb, nk_rect(0, 0, (float)W, (float)H), 0, C_BG);
    draw_floor(cb, (float)W, H - 96 * k - 260 * k, H - 96 * k, k);    /* under everything: it shows between the rows and panels */
    /* the title bar: the mark, the name, what it is */
    nk_fill_rect(cb, nk_rect(0, 0, (float)W, 112 * k), 0, C_DARK);
    nk_fill_rect(cb, nk_rect(0, 112 * k, (float)W, 1), 0, C_LINE);
    const float mw = draw_mark(cb, pad, 22 * k, 68 * k), nx = pad + mw + 18 * k;
    text(cb, f_title, nx, 28 * k, "Polygonizer", C_TEXT);      /* (Quit, bottom right, closes it: no second close button) */
    text(cb, f_small, nx + tw(f_title, "Polygonizer") + 24 * k, 48 * k, "Namco System 21, 22, Super 22, Gorgon and System 23 games, with LAN play for arcade cabinets", C_SEC);
    text(cb, f_small, W - pad - tw(f_small, version_text()), 48 * k, version_text(), C_SEC);
    if (S.tell_new && new_version[0]) { char b[80]; snprintf(b, sizeof b, "%s is out, on GitHub", new_version); text(cb, f_small, W - pad - tw(f_small, b), 48 * k + f_small->handle.height * 1.3f, b, C_AMBER); }
    const float top = 144 * k, bottom = H - 96 * k;

    if (screen == SC_MENU) {
        /* the games: a list that scrolls (the mouse wheel / two fingers on a touchpad, the bar on its right, or the chosen game kept
         * in view when the arrows or a pad move it) */
        const float lw = W * 0.30f, rowh = 76 * k, step = rowh + 8 * k, lh = bottom - top;
        const struct nk_rect list = nk_rect(pad, top, lw - pad, lh);
        const float hh = nfav ? 40 * k : 0;                                  /* with favourites: a heading over them, and one over the rest */
        #define ROW_Y(i) ((float)(i) * step + hh + ((i) >= nfav ? hh : 0))
        const float all = ROW_Y(NGAMES - 1) + rowh, sel_y = ROW_Y(place(sel_game)), maxs = all > lh ? all - lh : 0;
        static float scroll, aim; static int shown_sel = -1, dragging;      /* aim: where the list is going */
        if (nk_input_is_mouse_hovering_rect(in, list) && in->mouse.scroll_delta.y != 0) aim -= in->mouse.scroll_delta.y * step * 0.6f;
        /* a finger (a touch screen: SDL sends it as the mouse) or the mouse dragged on the list scrolls it, as on a phone; past a small
         * move it is a drag, and the row under the finger is not chosen when it lets go */
        static float grab_y, grab_scroll; static int grab, flung;
        const int held = in->mouse.buttons[NK_BUTTON_LEFT].down, was_flung = flung;
        if (held && !grab && !dragging && nk_input_has_mouse_click_down_in_rect(in, NK_BUTTON_LEFT, list, nk_true)) { grab = 1; grab_y = in->mouse.pos.y; grab_scroll = scroll; }
        if (!held) grab = flung = 0;
        if (grab && !flung && (in->mouse.pos.y - grab_y > 12 * k || grab_y - in->mouse.pos.y > 12 * k)) flung = 1;
        if (grab && flung) aim = scroll = grab_scroll - (in->mouse.pos.y - grab_y);
        static int shown_fav = -1; if (shown_fav != nfav) { shown_fav = nfav; shown_sel = -1; }      /* the list was re-ordered: the chosen game stays in view */
        if (sel_game != shown_sel) {                                         /* moved by the keys / a pad (or a hover): into view */
            const int at = place(sel_game); const float up = at == 0 || at == nfav ? sel_y - hh : sel_y;      /* its heading too */
            if (up < aim) aim = up;
            if (sel_y + rowh - aim > lh) aim = sel_y + rowh - lh;
            shown_sel = sel_game;
        }
        const struct nk_rect sbar = nk_rect(list.x + list.w + 6 * k, top, 10 * k, lh);
        if (maxs > 0) {
            if (nk_input_has_mouse_click_down_in_rect(in, NK_BUTTON_LEFT, nk_rect(sbar.x - 8 * k, sbar.y, sbar.w + 16 * k, sbar.h), nk_true)) dragging = 1;
            if (!in->mouse.buttons[NK_BUTTON_LEFT].down) dragging = 0;
            const float th = lh * lh / (lh + maxs);                          /* the thumb */
            if (dragging) aim = scroll = (in->mouse.pos.y - top - th / 2) / (lh - th) * maxs;
            if (aim < 0) aim = 0;
            if (aim > maxs) aim = maxs;
            glide(&scroll, aim, 16); if (scroll < 0) scroll = 0; if (scroll > maxs) scroll = maxs;
            nk_fill_rect(cb, sbar, 5 * k, C_PANEL);
            nk_fill_rect(cb, nk_rect(sbar.x, top + scroll / maxs * (lh - th), sbar.w, th), 5 * k, dragging ? C_SEC : C_SEL);
        } else scroll = aim = 0;
        nk_push_scissor(cb, list);
        static float hl = -1, hl_h; if (hl < 0 || hl_h != step) { hl = sel_y; hl_h = step; } glide(&hl, sel_y, 22);      /* the chosen row's surface slides from one to the next */
        if (nfav) { text(cb, f_small, pad, top + 6 * k - scroll, "Favourites", C_AMBER); if (nfav < NGAMES) text(cb, f_small, pad, top + ROW_Y(nfav) - hh + 6 * k - scroll, "All games", C_SEC); }
        for (int i = 0; i < NGAMES; i++) { const struct nk_rect r = nk_rect(pad, top + ROW_Y(i) - scroll, lw - pad, rowh); if (r.y + r.h >= top && r.y <= bottom) nk_fill_rect(cb, r, 8 * k, C_PANEL); }
        { const struct nk_rect r = nk_rect(pad, top + hl - scroll, lw - pad, rowh); const bool here = focus == 0 && bar < 0;      /* solid amber = where the keys / the pad are, as the buttons on the right; grey = the game they belong to */
          nk_fill_rect(cb, r, 8 * k, here ? C_AMBER : C_SEL); if (!here) nk_fill_rect(cb, nk_rect(r.x, r.y + 16 * k, 4 * k, r.h - 32 * k), 2 * k, C_DIM); }
        int star = -1;
        for (int q = 0; q < NGAMES; q++) {
            const int i = order[q];
            struct nk_rect r = nk_rect(pad, top + ROW_Y(q) - scroll, lw - pad, rowh);
            if (r.y + r.h < top || r.y > bottom) continue;                   /* scrolled out of the list */
            const bool in_list = nk_input_is_mouse_hovering_rect(in, list) && !dragging;
            if (in_list && !flung && nk_input_is_mouse_hovering_rect(in, r) && in->mouse.delta.x + in->mouse.delta.y != 0) { if (sel_game != i) sel_mode = 0; sel_game = i; shown_sel = i; focus = 0; bar = -1; }
            const struct nk_rect sr = nk_rect(r.x + r.w - 64 * k, r.y, 64 * k, rowh);       /* the star: a click there marks a favourite */
            const bool on_star = in_list && nk_input_is_mouse_hovering_rect(in, sr);
            if (on_star && !was_flung && nk_input_mouse_clicked(in, NK_BUTTON_LEFT, sr)) star = i;
            else if (in_list && !was_flung && nk_input_mouse_clicked(in, NK_BUTTON_LEFT, r)) { sel_game = i; shown_sel = i; focus = 1; sel_mode = 0; }
            const bool s = i == sel_game, here = s && focus == 0 && bar < 0;
            text(cb, f_big, r.x + 24 * k, r.y + 8 * k, games[i].name, here ? C_DARK : s ? C_TEXT : C_SEC);
            if (fav[i] || s || on_star) draw_star(cb, r.x + r.w - 32 * k, r.y + rowh / 2, 12 * k, here ? C_DARK : fav[i] || on_star ? C_AMBER : C_DIM, fav[i] ? here ? C_DARK : C_AMBER : here ? C_AMBER : s ? C_SEL : C_PANEL);
            char sub[160]; snprintf(sub, sizeof sub, "%s  \xC2\xB7  %s  \xC2\xB7  %s", games[i].year, board_text(&games[i]), i == last_game ? "Last played" : cabinets_text(&games[i]));
            text(cb, f_small, r.x + 24 * k, r.y + 44 * k, sub, here ? C_DARK : C_DIM);
        }
        if (star >= 0) fav_toggle(star);
        nk_push_scissor(cb, nk_rect(0, 0, (float)W, (float)H));
        /* the chosen game: picture, lines, the ways to play */
        const game_t *g = &games[sel_game];
        const float rx = lw + pad, rw = W - rx - pad;
        /* ONE LAYOUT FOR EVERY GAME: the picture, the logo, the lines and the buttons have the same places and sizes on every page, so nothing jumps
         * from one to the next. Worked out once a window size, from the page that needs the most: the longest text and the tallest column */
        const float headh = 32 * k, cgap = 24 * k, mw = (rw - cgap) / 2;
        static float most1, most2, mosth, mostb; static int for_w, for_h, for_t = -1;
        if (for_w != W || for_h != H || for_t != S.tests) {
            for_w = W; for_h = H; for_t = S.tests; most1 = most2 = mosth = mostb = 0;
            for (int q = 0; q < NGAMES; q++) {
                const game_t *a = &games[q]; ways_t w; plan_ways(a, &w); float v;
                if ((v = wrap(NULL, f_mid, 0, 0, rw, a->line1, C_TEXT)) > most1) most1 = v;
                if ((v = wrap(NULL, f_small, 0, 0, rw, a->line2, C_DIM)) > most2) most2 = v;
                for (int c = 0; c < 2; c++) if ((v = w.btn[c] * 56 * k + w.head[c] * headh + (w.head[c] > 1 ? (w.head[c] - 1) * 16 * k : 0)) > mostb) mostb = v;
                for (int i = 0; i < a->nmodes; i++) if (w.kind[i] >= 0 && (v = wrap(NULL, f_small, 0, 0, rw, no_stop(a->m[i].hint), C_SEC)) > mosth) mosth = v;
            }
            const float cap = (S.tests ? 416 : 312) * k; if (mostb > cap) mostb = cap;      /* (a page with more has slimmer buttons: Time Crisis II) */
        }
        float ph = rw * 0.58f * 9 / 16; if (ph > (bottom - top) * 0.46f) ph = (bottom - top) * 0.46f;
        { const float room = bottom - top - 20 * k - most1 - 6 * k - most2 - 18 * k - mostb - 8 * k - mosth; if (ph > room) ph = room; if (ph < 90 * k) ph = 90 * k; }
        const float pw = ph * 16 / 9, px = rx;                              /* the picture (16:9, an action shot): the screen's one bright thing */
        #define SLIM(w) (fminf(1, fminf((mostb - (w).head[0] * headh - ((w).head[0] > 1 ? 16 * k : 0)) / ((w).btn[0] * 56 * k + 0.01f), (mostb - (w).head[1] * headh - ((w).head[1] > 1 ? 16 * k : 0)) / ((w).btn[1] * 56 * k + 0.01f))))
        /* the change to another game: its picture and logo come up over the last one's, its words after the last ones have gone */
        static int cur = -1, was = -1; static float t0; static ways_t wp;
        if (cur != sel_game) { was = cur < 0 ? sel_game : cur; cur = sel_game; t0 = g_t; plan_ways(g, &wp); }
        float u = still ? 1 : (g_t - t0) / 0.26f; if (fade_from >= 0) { was = fade_from; u = fade_at; } if (u > 1) u = 1;
        if (u >= 1 && fade_from < 0) was = cur;
        const float e = u * u * (3 - 2 * u), out = u < 0.4f ? 1 - u / 0.4f : 0, inn = u < 0.4f ? 0 : (u - 0.4f) / 0.6f;
        const game_t *o = &games[was];
        nk_fill_rect(cb, nk_rect(px - 1, top - 1, pw + 2, ph + 2), 8 * k, C_LINE);   /* a hairline round it */
        const struct nk_rect pr = nk_rect(px, top, pw, ph), lr = nk_rect(px + pw + 40 * k, top + ph * 0.06f, rw - pw - 40 * k, ph * 0.88f);
        if (was != cur) picture(cb, was, pr, 1);
        picture(cb, cur, pr, was == cur ? 1 : e);
        draw_scan(cb, pr, k);
        if (lr.w > 120 * k) { if (was != cur) logo(cb, was, lr, 1 - e); logo(cb, cur, lr, was == cur ? 1 : e); }
        float y = top + ph + 20 * k;
        if (out > 0 && was != cur) { wrap(cb, f_mid, rx, y, rw, o->line1, fade(C_TEXT, out)); wrap(cb, f_small, rx, y + wrap(NULL, f_mid, 0, 0, rw, o->line1, C_TEXT) + 6 * k, rw, o->line2, fade(C_DIM, out)); }
        else { const float a = was == cur ? 1 : inn; const float h1 = wrap(cb, f_mid, rx, y, rw, g->line1, fade(C_TEXT, a)); wrap(cb, f_small, rx, y + h1 + 6 * k, rw, g->line2, fade(C_DIM, a)); }
        y += most1 + 6 * k + most2 + 18 * k;
        /* the ways to play, in groups under a heading each; a button shows its label without the group's prefix ("Test: ", "Party: "). One that is there
         * on both pages just stays; the others come and go with the words */
        static const char *heads[4] = { "Play", "Test on this PC", "Party  \xC2\xB7  split screen on this PC", "Link  \xC2\xB7  with the other cabinets" };
        if (u >= 1 || was == cur) plan_ways(g, &wp);                          /* (Test ways switched on or off) */
        ways_t wo; plan_ways(o, &wo); const bool leaving = was != cur && out > 0;
        for (int pass = was != cur ? 0 : 1; pass < 2; pass++) {               /* 0: the last game's, only to know (and fade) them; 1: this one's */
            const game_t *a = pass ? g : o; const ways_t *w = pass ? &wp : &wo;
            float cy[2] = { y, y }; int last_kind[2] = { -1, -1 }; const float sl = SLIM(*w), mh = 48 * k * sl, gap = 8 * k * sl, osl = SLIM(pass ? wo : wp);
            for (int n = 0; n < w->n; n++) {
                const int i = w->order[n], col = w->col[i], kd = w->kind[i]; const float x = rx + col * (mw + cgap);
                if (kd != last_kind[col]) {                                   /* a new group: its heading (closer to its buttons than to the group above) */
                    if (last_kind[col] >= 0) cy[col] += 16 * k;
                    bool both = was == cur; if (!both && col == 0 && last_kind[0] < 0) both = true;      /* ("Play" is on every page) */
                    if (pass ? both || !leaving : leaving && !both) text(cb, f_small, x, cy[col], heads[kd], fade(C_SEC, both ? 1 : pass ? inn : out));
                    cy[col] += headh; last_kind[col] = kd;
                }
                const struct nk_rect r = nk_rect(x, cy[col], mw, mh); cy[col] += mh + gap;
                if (r.y + r.h > bottom) continue;
                char lab[96]; snprintf(lab, sizeof lab, "%s", a->m[i].label + (kd == 2 ? 7 : kd == 1 || kd == 3 ? 6 : 0));
                { char *t = strstr(lab, " on this PC"); if (t && kd == 1 && !t[11]) *t = 0; }
                if (lab[0] >= 'a' && lab[0] <= 'z') lab[0] = (char)(lab[0] - 32);
                if (!pass && !leaving) continue;
                bool stays = was == cur;
                if (!stays) {
                    ways_t other = pass ? wo : wp; const game_t *og = pass ? o : g; float oy[2] = { y, y }; int ok[2] = { -1, -1 };      /* the same button in the same place there? */
                    for (int m = 0; m < other.n && !stays; m++) { const int q = other.order[m], c = other.col[q]; if (other.kind[q] != ok[c]) { oy[c] += headh + (ok[c] >= 0 ? 16 * k : 0); ok[c] = other.kind[q]; } stays = c == col && fabsf(osl - sl) < 0.01f && fabsf(oy[c] - r.y) < 1 && !strcmp(og->m[q].label, a->m[i].label); oy[c] += mh + gap; }
                }
                if (!pass && stays) continue;
                if (pass && nk_input_is_mouse_hovering_rect(in, r) && in->mouse.delta.x + in->mouse.delta.y != 0) { focus = 1; sel_mode = i; bar = -1; }
                const bool s = pass && focus == 1 && bar < 0 && i == sel_mode; const float al = stays ? 1 : pass ? (leaving ? 0 : inn) : out;
                if (al > 0) {
                    if (!s) nk_fill_rect(cb, nk_rect(r.x - 1, r.y - 1, r.w + 2, r.h + 2), 8 * k, fade(C_LINE, al));
                    nk_fill_rect(cb, r, 8 * k, fade(s ? C_AMBER : C_PANEL, al));      /* the chosen way: the amber, nothing else is */
                    text(cb, f_mid, r.x + 20 * k, r.y + (mh - f_mid->handle.height) / 2 - 1 * k, lab, fade(s ? C_DARK : C_TEXT, al));
                }
                if (pass && nk_input_mouse_clicked(in, NK_BUTTON_LEFT, r)) { sel_mode = i; focus = 1; start_mode(sel_game, i, false); }
            }
        }
        if (focus == 1) {                                                    /* what the chosen way does, under the buttons: always in the same place */
            const float hy = bottom - mosth < y + mostb + 8 * k ? bottom - mosth : y + mostb + 8 * k;
            wrap(cb, f_small, rx, hy, rw, no_stop(g->m[sel_mode].hint), fade(C_SEC, was == cur ? 1 : inn));
        }
    } else if (screen == SC_SETTINGS && test_page) {
        text(cb, f_big, pad, top, "Test the controls", C_TEXT); test_draw(cb, W, H, k, pad, top);
    } else if (screen == SC_SETTINGS && ws_on()) {        /* setting a wheel up: one thing asked at a time (wheel_setup.h) */
        char b[120]; const char *nm = SDL_JoystickName(WS.js); snprintf(b, sizeof b, "Setting up: %.80s", nm ? nm : "the wheel"); text(cb, f_big, pad, top, b, C_TEXT);
        text_c(cb, f_title, W / 2.0f, H * 0.36f, WS.ph == 1 ? ws_step[WS.step].ask : "Now let everything go back", WS.ph == 1 ? C_AMBER : C_TEXT);
        snprintf(b, sizeof b, "Step %d of %d", WS.step + 1, WS_STEPS); text_c(cb, f_mid, W / 2.0f, H * 0.36f + 84 * k, b, C_SEC);
        text_c(cb, f_small, W / 2.0f, H * 0.36f + 130 * k, "Enter on the keyboard skips what the wheel does not have. Esc stops, and nothing is changed.", C_DIM);
    } else if (screen == SC_SETTINGS) {
        if (sel_set >= SET_ROWS) sel_set = 0;
        static const char *names[SET_N] = { [SET_ROMS] = "ROMs folder", [SET_GFX] = "Picture and sound", [SET_PADS] = "Controllers", [SET_TIP] = "Menu reminder when a game starts",
                                             [SET_SCREEN] = "Launcher look", [SET_NEW] = "Tell me about new versions", [SET_SETUP] = "First-time setup",
                                             [SET_AUTO] = "Start a game when Windows starts", [SET_DELAY] = "Countdown before it starts", [SET_CLOSED] = "When that game closes",
                                             [SET_SOUND] = "Sound with several players on this PC", [SET_LIGHTS] = "Link status lights", [SET_ADDR] = "This PC's network address",
                                             [SET_TESTS] = "Test modes", [SET_RECORD] = "Session recordings" };
        static char rom_value[200], rom_hint[300];
        if (!gfx_page && !pad_page) {
            int of; const int have = roms_ready(&of); const size_t rl = strlen(roms_dir); size_t cut = rl > 44 ? rl - 41 : 0; while (cut && cut < rl && ((unsigned char)roms_dir[cut] & 0xC0) == 0x80) cut++;
            if (!*roms_dir) snprintf(rom_value, sizeof rom_value, "Choose"); else if (of) snprintf(rom_value, sizeof rom_value, "%s%s  (%d of %d games)", cut ? "..." : "", roms_dir + cut, have, of); else snprintf(rom_value, sizeof rom_value, "%s%s", cut ? "..." : "", roms_dir + cut);
            snprintf(rom_hint, sizeof rom_hint, "Where your ROM files are, which games are ready, and what the others need. You can also drop the folder on this window.");
        }
        const char *hints[SET_N] = {
            [SET_AUTO] = "When Windows signs in, the launcher opens, counts down and starts this game. On a cabinet PC, set Windows to sign in automatically.",
            [SET_DELAY] = "How long the countdown waits before the game starts. Any key or button during the countdown opens the menu instead.",
            [SET_CLOSED] = "After an automatic start: restart the game whenever it closes, so the cabinet always returns to attract mode.",
            [SET_SCREEN] = "Full screen or a window, the colours, and screenshots or your own box art.",
            [SET_TESTS] = "Shows the Test ways to play: several linked windows on this PC, to check the link without a second cabinet.",
            [SET_TIP] = "With a controller connected, each game says for a few seconds how to open its menu: click the right stick, or hold Start. Off hides that message.",
            [SET_GFX] = "Resolution, widescreen, volume and more, set once for every game instead of in each one.",
            [SET_SOUND] = "Party and other linked ways on one PC. Player 1 only, or every player's own game heard at once. Takes effect at the next start.",
            [SET_PADS] = "See the sticks move, and centre them if a game steers, flies or aims by itself.",
            [SET_LIGHTS] = "Small lights in a corner of each linked game that show which cabinets it can hear.",
            [SET_RECORD] = "Each game keeps its last session's inputs (a few KB) so a problem can be replayed. Off keeps none.",
            [SET_ROMS] = rom_hint,
            [SET_NEW] = "On asks GitHub once at each start whether a newer version is out, and says so here. Nothing is downloaded, and nothing about you is sent.",
            [SET_SETUP] = "The page that opens the first time: the ROMs folder, a controller check and the screen type.",
            [SET_ADDR] = "The address to type into the other cabinets' Network page when setting the addresses by hand." };
        text(cb, f_big, pad, top, roms_page ? "ROMs folder" : gfx_page ? "Picture and sound for all games" : pad_page ? "Controllers" : setup_page ? "Welcome. Three things to set up" : look_page ? "Launcher look" : "Settings", C_TEXT);
        /* the sections: a name in the margin beside its first row, and a little room above it */
        static const char *const sect_set[SET_N] = { [SET_ROMS] = "Games", [SET_SCREEN] = "This launcher", [SET_AUTO] = "Cabinet", [SET_SOUND] = "Linked play", [SET_TESTS] = "Testing" };
        const char *sect[SET_N + NGFX + 1] = { 0 }; const bool plain = !roms_page && !gfx_page && !pad_page && !setup_page && !look_page;
        if (plain) for (int i = 0; i < SET_N; i++) sect[i] = sect_set[i];
        if (gfx_page) sect[NGFX] = "";                   /* (Back: only the room) */
        if (gfx_page) for (int i = 0; i < NGFX; i++) sect[i] = !strcmp(gfx[i].key, "resolution") ? "Picture" : !strcmp(gfx[i].key, "menu_size") ? "Screen extras" : !strcmp(gfx[i].key, "volume") ? "Sound" : !strcmp(gfx[i].key, "practice") ? "Play" : NULL;
        int nsect = 0; for (int i = 1; i < SET_ROWS; i++) nsect += sect[i] != NULL; const float gap = 14 * k, side = plain || gfx_page ? 210 * k : 0;
        float y = top + 64 * k; const float fit = (bottom - y - 84 * k - nsect * gap) / SET_ROWS - 8 * k, rowh = fit < 60 * k ? fit : 60 * k;   /* (the hint keeps its place under them) */
        const float w = (W - 2 * pad < 1200 * k + side ? W - 2 * pad : 1200 * k + side) - side;   /* a column, so a name and its value are read together */
        static char addrs[4][48]; static int na; static Uint64 addr_at;      /* this PC's addresses, read every 2 s */
        if (SDL_GetTicks64() >= addr_at) { na = my_addresses(addrs, 4); addr_at = SDL_GetTicks64() + 2000; }
        static const char *const up_name[UP_N] = { "ROMs folder", "Controller", "Screen type", "Done: to the games" };
        const char *const up_hint[UP_N] = { rom_hint, "Press any button on the controller: its name and the button appear here. Enter on the keyboard shows the sticks and centres them. The games also play from the keyboard.",
                                            gfx_screen()->hint, "Everything here can be changed later in Settings." };
        static const char *const lk_name[LK_N] = { "Launcher display", "Colours", "Game pictures", "Back" };
        static const char *const lk_hint[LK_N] = { "Show this launcher full screen or in a window.", "The launcher's own colours. The games are not changed.",
            "Box art uses your own pictures: a folder called covers beside the launcher, with a PNG for each game named as its folder in games, such as Rave Racer.png. A game without one keeps its screenshot.", "" };
        static const char *const rp_name[RP_N] = { "Choose the folder", "Find them for me", "Look again", "Back" };
        const char *const rp_hint[RP_N] = { "The folder with your ROM files, or drop it on this window. The files can have any name, be in folders inside it, unpacked, or .7z: the launcher knows them by what is in them. Yours are only read, never changed.",
            "Searches this PC's drives for a folder with ROM files these games use. It takes a minute or two.", "After adding files to the folder.", "" };
        const int rows = SET_ROWS; const bool gp = gfx_page, pp = pad_page, up = setup_page, lk = look_page, rp = roms_page;                   /* (a click below may change the page) */
        float down = 0;
        for (int i = 0; i < rows && gp == gfx_page && pp == pad_page && up == setup_page && lk == look_page && rp == roms_page; i++) {
            if (i && sect[i]) down += gap;
            struct nk_rect r = nk_rect(pad + side, y + down + i * (rowh + 8 * k), w, rowh);
            if (sect[i]) text(cb, f_small, pad, r.y + (rowh - f_small->handle.height) / 2, sect[i], C_AMBER);
            if (nk_input_is_mouse_hovering_rect(in, r) && in->mouse.delta.x + in->mouse.delta.y != 0) { sel_set = i; bar = -1; }
            const bool s = i == sel_set && bar < 0;
            nk_fill_rect(cb, r, 8 * k, s ? C_AMBER : C_PANEL);
            char pl[64] = "Back", pv[96] = ""; if (pp && i < 2) eng_pad_text(i, pl, sizeof pl, pv, sizeof pv);
            else if (pp && i == PD_WHEEL) { const int n = ws_ndev(), at = n ? ws_dev(wheel_sel % n) : -1; const char *nm = at >= 0 ? SDL_JoystickNameForIndex(at) : NULL; snprintf(pl, sizeof pl, "Set up a wheel");
                if (WS.done[0]) snprintf(pv, sizeof pv, "%s", WS.done); else if (n) snprintf(pv, sizeof pv, "%.60s%s", nm ? nm : "Wheel", ws_find(at) >= 0 ? " (set up)" : ""); else snprintf(pv, sizeof pv, "None found"); }
            else if (pp && i == PD_FORGET) { snprintf(pl, sizeof pl, "Forget the wheels set up here"); if (ws_n) snprintf(pv, sizeof pv, "%d set up", ws_n); else snprintf(pv, sizeof pv, "None"); }
            else if (pp && i == PD_TEST) { snprintf(pl, sizeof pl, "Test the controls"); snprintf(pv, sizeof pv, "Open"); }
            text(cb, f_mid, r.x + 24 * k, r.y + (rowh - f_mid->handle.height) / 2, rp ? rp_name[i] : pp ? pl : !gp && setup_page ? up_name[i] : !gp && look_page ? lk_name[i] : !gp ? names[i] : i < NGFX ? gfx[i].name : "Back", s ? C_DARK : C_SEC);
            char v[200] = "";
            if (rp) { if (i == RP_DIR) snprintf(v, sizeof v, "%s", rom_value); }
            else if (gp) { if (i < NGFX) snprintf(v, sizeof v, "%s", gfx[i].sel ? gfx[i].label[gfx[i].sel - 1] : gfx[i].none ? gfx[i].none : "Each game's own"); }
            else if (pp) snprintf(v, sizeof v, "%s", pv);
            else if (setup_page) {
                int n = 0; while (n < 8 && eng_pad_nth(n)) n++; const gfx_t *x = gfx_screen();
                if (i == UP_ROMS) snprintf(v, sizeof v, "%s", rom_value);
                else if (i == UP_PADS) { if (pad_seen[0]) snprintf(v, sizeof v, "%s", pad_seen); else if (n) snprintf(v, sizeof v, "%d connected", n); else snprintf(v, sizeof v, "None: the keyboard"); }
                else if (i == UP_SCREEN) snprintf(v, sizeof v, "%s", x->sel ? x->label[x->sel - 1] : "Each game's own");
            } else if (look_page) {
                if (i == LK_SCREEN) snprintf(v, sizeof v, "%s", S.windowed ? "Window" : "Full screen");
                else if (i == LK_THEME) snprintf(v, sizeof v, "%s", themes[S.theme < 0 || S.theme >= NTHEMES ? 0 : S.theme].name);
                else if (i == LK_PICS) { if (S.covers) snprintf(v, sizeof v, "Box art (%d found)", ncovs); else snprintf(v, sizeof v, "Screenshots"); }
            } else switch (i) {
            case SET_SETUP: snprintf(v, sizeof v, "Open"); break;
            case SET_PADS: { int n = 0; while (n < 8 && eng_pad_nth(n)) n++; snprintf(v, sizeof v, n ? "%d connected" : "None connected", n); break; }
            case SET_GFX: if (gfx_count()) snprintf(v, sizeof v, "%d set here", gfx_count()); else snprintf(v, sizeof v, "Each game's own"); break;
            case SET_ROMS: snprintf(v, sizeof v, "%s", rom_value); break;
            case SET_AUTO: if (S.auto_game < 0) snprintf(v, sizeof v, "Off"); else snprintf(v, sizeof v, "%s: %s", games[S.auto_game].name, games[S.auto_game].m[S.auto_mode].label); break;
            case SET_DELAY: snprintf(v, sizeof v, "%d seconds", S.delay); break;
            case SET_CLOSED: snprintf(v, sizeof v, "%s", S.restart ? "Restart the game" : "Return to this menu"); break;
            case SET_SCREEN: snprintf(v, sizeof v, "%s, %s", S.windowed ? "Window" : "Full screen", themes[S.theme < 0 || S.theme >= NTHEMES ? 0 : S.theme].name); break;
            case SET_NEW: snprintf(v, sizeof v, "%s", S.tell_new ? "On" : "Off"); break;
            case SET_TIP: snprintf(v, sizeof v, "%s", S.no_tip ? "Off" : "On"); break;
            case SET_SOUND: snprintf(v, sizeof v, "%s", S.all_sound ? "All players" : "Player 1 only"); break;
            case SET_TESTS: snprintf(v, sizeof v, "%s", S.tests ? "Shown" : "Hidden"); break;
            case SET_LIGHTS: snprintf(v, sizeof v, "%s", all_on("lights", "bottom-left") ? "On" : "Off"); break;
            case SET_RECORD: snprintf(v, sizeof v, "%s", all_on("record", "off") ? "On" : "Off"); break;
            case SET_ADDR: if (na) snprintf(v, sizeof v, "%s%s%s", addrs[0], na > 1 ? "   " : "", na > 1 ? addrs[1] : ""); else snprintf(v, sizeof v, "No network"); break;
            }
            text(cb, f_mid, r.x + w - tw(f_mid, v) - 24 * k, r.y + (rowh - f_mid->handle.height) / 2, v, s ? C_DARK : C_DIM);
            if (nk_input_mouse_clicked(in, NK_BUTTON_LEFT, r)) { sel_set = i; bar = -1; act(SDLK_RETURN, win); }
        }
        static const char *pad_hint[PD_N] = { "Let go of both sticks, then press this. Every game then takes where they rest as the middle. Left undoes it.",
            "How far a stick must move before a game notices, on top of each game's own. Raise it if a stick will not stay still.",
            "For a wheel, stick or pedals the games do not know by themselves: turn and press what is asked, and every game takes it as a controller. One already set up in a game's own Controls menu is best left as it is.",
            "Every wheel set up here goes back to how it was.", "Shows every wheel, controller and light gun, with each axis and button as it moves.", "" };
        if (pad_page) {                                                  /* the sticks as the games see them */
            const float R = 62 * k, by = y + PD_N * (rowh + 8 * k) + 158 * k; int n = 0;
            for (; n < 3; n++) {
                SDL_GameController *gc = eng_pad_nth(n); if (!gc) break;
                const float bx = pad + n * 420 * k; char nm[80]; snprintf(nm, sizeof nm, "%s", SDL_GameControllerName(gc) ? SDL_GameControllerName(gc) : "Controller");
                while (strlen(nm) > 4 && tw(f_small, nm) > 390 * k) { nm[strlen(nm) - 1] = 0; memcpy(nm + strlen(nm) - 3, "...", 3); }
                text(cb, f_small, bx + 24 * k, by - R - 44 * k, nm, C_TEXT);
                for (int s = 0; s < 2; s++) {
                    const float cx = bx + 24 * k + R + s * (2 * R + 28 * k), cy = by, x = eng_pad_axis(gc, (SDL_GameControllerAxis)(s * 2)) / 32768.0f, yy = eng_pad_axis(gc, (SDL_GameControllerAxis)(s * 2 + 1)) / 32768.0f;
                    nk_fill_circle(cb, nk_rect(cx - R, cy - R, 2 * R, 2 * R), C_PANEL); nk_stroke_circle(cb, nk_rect(cx - R, cy - R, 2 * R, 2 * R), 2 * k, C_DIM);
                    nk_stroke_line(cb, cx - 8 * k, cy, cx + 8 * k, cy, k, C_DIM); nk_stroke_line(cb, cx, cy - 8 * k, cx, cy + 8 * k, k, C_DIM);
                    nk_fill_circle(cb, nk_rect(cx + x * (R - 9 * k) - 9 * k, cy + yy * (R - 9 * k) - 9 * k, 18 * k, 18 * k), C_AMBER);
                    char b[60]; snprintf(b, sizeof b, "%s  %+d%%  %+d%%", s ? "Right" : "Left", (int)(x * 100), (int)(yy * 100)); text_c(cb, f_small, cx, cy + R + 10 * k, b, C_SEC);
                }
            }
            if (!n) text(cb, f_small, pad + 24 * k, by - R, "Connect a controller to see its sticks here.", C_SEC);
        }
        if (roms_page) {                                                 /* which games are ready, and why the others are not */
            float gy = y + RP_N * (rowh + 8 * k) + 118 * k; char b[200]; int of; const int have = roms_ready(&of);
            if (finder_busy()) { finder_text(b, sizeof b); text(cb, f_mid, pad + 24 * k, gy, b, C_AMBER); }
            else {
                snprintf(b, sizeof b, have == of ? "All %d games are ready to play" : "%d of the %d games are ready to play. Not ready:", have, of); text(cb, f_mid, pad + 24 * k, gy, b, have == of ? nk_rgb(96, 208, 120) : C_TEXT); gy += 44 * k;
                const int per = (int)((bottom - gy) / (30 * k)) > 1 ? (int)((bottom - gy) / (30 * k)) : 1, cols = W > 1500 * k ? 3 : 2; const float cw = (W - 2 * pad - 24 * k) / cols; int n = 0; bool z;
                for (int g = 0; g < NGAMES; g++) { const int l = lacking(&games[g]); const rf_job *j = finder_of(&games[g]); const bool part = !l && j && j->state == 3; if (!nlack || (!l && !part) || unpacked(&games[g], &z)) continue;
                    if (n >= per * cols) break;
                    const int all = j ? rf_set[j->set].n : 0;
                    if (n == per * cols - 1 && of - have > per * cols) snprintf(b, sizeof b, "and %d more", of - have - n); else if (part) snprintf(b, sizeof b, "%s: may not start, %d of its %d files not recognised", games[g].name, j->miss, all); else if (j && j->state == 3 && j->miss < all) snprintf(b, sizeof b, "%s: %d of its %d files missing", games[g].name, j->miss, all); else if (j && j->state == 1) snprintf(b, sizeof b, "%s: a shared file is missing", games[g].name); else snprintf(b, sizeof b, "%s: not found", games[g].name);
                    text(cb, f_small, pad + 24 * k + cw * (float)(n / per), gy + 30 * k * (float)(n % per), b, C_SEC); n++; }
            }
        }
        const char *hint = roms_page ? rp_hint[sel_set] : pad_page ? pad_hint[sel_set] : !gfx_page && setup_page ? up_hint[sel_set] : !gfx_page && look_page ? lk_hint[sel_set] : !gfx_page ? hints[sel_set] : sel_set < NGFX ? gfx[sel_set].hint : "Settings a game does not have are left alone. A game's own menu can still change them while it runs.";
        if (hint[0]) wrap(cb, f_small, pad + side + 24 * k, y + nsect * gap + SET_ROWS * (rowh + 8 * k) + 12 * k, w - 48 * k, no_stop(hint), C_SEC);   /* under the rows */
    } else if (screen == SC_RUNNING) {                   /* until the game's window is up: the menu does not sit frozen meanwhile */
        static const char *dots[4] = { "", ".", "..", "..." };
        char b[200]; snprintf(b, sizeof b, "Starting %s", games[run_game].name);
        const float x = W / 2.0f - tw(f_title, b) / 2;                      /* centred without the dots, so it stays still as they grow */
        strcat(b, dots[(SDL_GetTicks64() - run_since) / 400 % 4]);
        text(cb, f_title, x, H * 0.38f, b, C_TEXT);
        text_c(cb, f_mid, W / 2.0f, H * 0.38f + 80 * k, games[run_game].m[run_mode].label, C_AMBER);
    } else if (screen == SC_COUNTDOWN || screen == SC_RESTART) {
        const game_t *g = &games[S.auto_game >= 0 ? S.auto_game : 0];
        const int left = (int)((count_until > SDL_GetTicks64() ? count_until - SDL_GetTicks64() : 0) + 999) / 1000;
        char b[200]; snprintf(b, sizeof b, "%s %s in %d", screen == SC_RESTART ? "Restarting" : "Starting", g->name, left);
        text_c(cb, f_title, W / 2.0f, H * 0.38f, b, C_TEXT);
        text_c(cb, f_mid, W / 2.0f, H * 0.38f + 80 * k, g->m[S.auto_mode].label, C_AMBER);
        text_c(cb, f_mid, W / 2.0f, H * 0.62f, "Press any key or button to open the menu", C_DIM);
    } else if (screen == SC_ROMS && lack_game >= 0) {
        /* A GAME CANNOT START: each zip it needs, there or not, and what to do. In plain words, by shape as well as colour */
        const game_t *g = &games[lack_game]; const float w = W - 2 * pad < 1100 * k ? W - 2 * pad : 1100 * k, x = (W - w) / 2; float y = H * 0.13f; char b[1400]; int gone = 0, seven = 0;
        for (int i = 0; i < nlack; i++) { gone += lack[i].st == 0; seven += lack[i].st == 2; }
        if (finder_busy()) { snprintf(b, sizeof b, "Looking for %s", g->name); text(cb, f_title, x, y, b, C_TEXT); finder_text(b, sizeof b); text(cb, f_mid, x, y + 80 * k, b, C_AMBER); wrap(cb, f_mid, x, y + 130 * k, w, "Reading what is inside the files in your ROMs folder. The game starts by itself if they are there. Esc goes back.", C_SEC); goto lack_drawn; }
        snprintf(b, sizeof b, "%s can't start yet", g->name); text(cb, f_title, x, y, b, C_TEXT); y += 66 * k;
        snprintf(b, sizeof b, "%s", seven && !gone ? "One of the game's ROM files is in the wrong format:" : gone + seven == 1 ? "One of the game's ROM files is missing:" : gone + seven ? "Some of the game's ROM files are missing:" : "Its ROM files were found, but something inside is missing:"); text(cb, f_mid, x, y, b, C_SEC); y += 50 * k;
        for (int i = 0; i < nlack; i++, y += 62 * k) {
            const struct nk_rect r = nk_rect(x, y, w, 54 * k); const int in_it = nbad && lack[i].st == 1 ? bad_in(lack[i].z) : 0; const bool ok = lack[i].st == 1 && !in_it; const struct nk_color c = ok ? nk_rgb(96, 208, 120) : nk_rgb(255, 120, 96); const float cx = r.x + 30 * k, cy = r.y + r.h / 2, q = 9 * k;
            nk_fill_rect(cb, r, 8 * k, C_PANEL);
            if (ok) { nk_stroke_line(cb, cx - q, cy, cx - q * 0.2f, cy + q * 0.8f, 3.5f * k, c); nk_stroke_line(cb, cx - q * 0.2f, cy + q * 0.8f, cx + q, cy - q * 0.8f, 3.5f * k, c); }
            else { nk_stroke_line(cb, cx - q, cy - q, cx + q, cy + q, 3.5f * k, c); nk_stroke_line(cb, cx - q, cy + q, cx + q, cy - q, 3.5f * k, c); }
            text(cb, f_mid, r.x + 62 * k, r.y + 11 * k, lack[i].z, C_TEXT);
            char part[60]; snprintf(part, sizeof part, "Found, but %d file%s missing inside", in_it, in_it == 1 ? " is" : "s are");
            const char *t = ok ? "Found" : in_it ? part : lack[i].st == 2 ? "Found as a .7z file that could not be unpacked" : "MISSING"; text(cb, f_mid, r.x + r.w - tw(f_mid, t) - 24 * k, r.y + 11 * k, t, c);
        }
        y += 10 * k; b[0] = 0;
        if (nbad && !gone && !seven) {
            snprintf(b, sizeof b, "Missing: ");
            for (int i = 0; i < nbad && i < 8; i++) snprintf(b + strlen(b), sizeof b - strlen(b), "%s%s", i ? ", " : "", bad[i]);
            if (nbad > 8) snprintf(b + strlen(b), sizeof b - strlen(b), " and %d more", nbad - 8);
            y += wrap(cb, f_small, x, y, w, b, C_SEC) + 8 * k;
            int z = 0; for (int i = 0, m = 0; i < nlack; i++) if (bad_in(lack[i].z) > m) { m = bad_in(lack[i].z); z = i; }
            snprintf(b, sizeof b, "Looked in: %s", lack_at(z)); y += wrap(cb, f_small, x, y, w, b, C_SEC) + 16 * k;
            snprintf(b, sizeof b, "This copy of %s is damaged or not complete%s. Replace it with another copy of %s from a full (\"non-merged\") MAME collection, then choose Try again.", lack[z].z, *roms_dir && finder_done ? ", and the missing files are nowhere else in your ROMs folder" : "", lack[z].z);
        } else {
            const size_t rl = strlen(roms_dir); size_t cut = rl > 60 ? rl - 57 : 0; while (cut && cut < rl && ((unsigned char)roms_dir[cut] & 0xC0) == 0x80) cut++;
            bool shared = false; for (int i = 0; i < nlack; i++) shared |= lack[i].st == 0 && !strncmp(lack[i].z, "namco", 5);
            if (!*roms_dir) snprintf(b, sizeof b, "Choose the folder where you keep your MAME ROMs, and the launcher will look for %s.", gone + seven == 1 ? "it" : "them");
            else if (!dir_exists(roms_dir)) snprintf(b, sizeof b, "Your ROMs folder can't be opened: %s. If it is on another drive, check that the drive is plugged in.", roms_dir);
            else if (seven && !gone) snprintf(b, sizeof b, "The .7z file could not be opened on this PC. Unpack it into the same folder and choose Try again.");
            else snprintf(b, sizeof b, "Looked in %s%s and the folders inside it. Put the missing file%s there, under any name, and choose Try again, or choose another folder.", cut ? "..." : "", roms_dir + cut, gone + seven == 1 ? "" : "s");
            if (gone && SDL_AtomicGet(&RF.shut)) snprintf(b + strlen(b), sizeof b - strlen(b), " There are .7z files in there that this PC could not open: if it is in one of those, unpack it first.");
            if (shared) snprintf(b + strlen(b), sizeof b - strlen(b), " Files that start with \"namco\" are small extra ones that several Namco games share.");
        }
        y += wrap(cb, f_mid, x, y, w, b, C_TEXT) + 30 * k;
        const char *bt[3] = { "Choose ROMs folder", "Try again", "Back" }; float bx = x;
        for (int i = 0; i < 3; i++) {
            const float bw = tw(f_mid, bt[i]) + 56 * k; const struct nk_rect r = nk_rect(bx, y, bw, 56 * k); if (nk_input_is_mouse_hovering_rect(in, r) && in->mouse.delta.x + in->mouse.delta.y != 0) lack_btn = i; const bool s = i == lack_btn;
            nk_fill_rect(cb, nk_rect(r.x - 2, r.y - 2, r.w + 4, r.h + 4), 10 * k, s ? C_AMBER : C_LINE); nk_fill_rect(cb, r, 10 * k, s ? C_SEL : C_PANEL); text(cb, f_mid, r.x + 28 * k, r.y + 13 * k, bt[i], s ? C_TEXT : C_SEC);
            if (nk_input_mouse_clicked(in, NK_BUTTON_LEFT, r)) { lack_btn = i; lack_act(SDLK_RETURN); break; }
            bx += bw + 20 * k;
        }
        lack_drawn:;
    } else if (screen == SC_QUIT) {
        text_c(cb, f_big, W / 2.0f, H * 0.40f, "Close the launcher?", C_TEXT);
        /* two buttons, each with its keys inside (mouse, touch, keyboard or pad: all four name the same choice) */
        const char *qb[2] = { "Quit", "Cancel" }, *qk[2][2] = { { "Enter", "A" }, { "Esc", "B" } };
        float bw[2], gap = 24 * k;
        for (int i = 0; i < 2; i++) bw[i] = 24 * k + tw(f_mid, qb[i]) + 20 * k + (tw(f_small, qk[i][0]) + 16 * k) + 4 * k + (tw(f_small, qk[i][1]) + 16 * k) + 20 * k;
        const float wmax = bw[0] > bw[1] ? bw[0] : bw[1], by = H * 0.40f + 72 * k, bh = 56 * k;
        for (int i = 0; i < 2; i++) {
            struct nk_rect r = nk_rect(W / 2.0f - wmax - gap / 2 + i * (wmax + gap), by, wmax, bh);
            const bool h = nk_input_is_mouse_hovering_rect(in, r);
            nk_fill_rect(cb, nk_rect(r.x - 1, r.y - 1, r.w + 2, r.h + 2), 10 * k, i == 0 ? C_AMBER : C_LINE);
            nk_fill_rect(cb, r, 10 * k, h ? C_SEL : C_PANEL);
            float x = r.x + 24 * k;
            text(cb, f_mid, x, r.y + 13 * k, qb[i], h || i == 0 ? C_TEXT : C_SEC);
            x = r.x + r.w - 20 * k - ((tw(f_small, qk[i][0]) + 16 * k) + 4 * k + (tw(f_small, qk[i][1]) + 16 * k));
            for (int j = 0; j < 2; j++) {                   /* the keys at the right of the button, as keycaps */
                const float w = tw(f_small, qk[i][j]) + 16 * k, cy = r.y + (bh - 32 * k) / 2;
                nk_fill_rect(cb, nk_rect(x, cy, w, 32 * k), 6 * k, C_LINE);
                nk_fill_rect(cb, nk_rect(x + 1, cy + 1, w - 2, 32 * k - 2), 5 * k, h ? C_PANEL : C_DARK);
                text(cb, f_small, x + 8 * k, cy + 3 * k, qk[i][j], C_SEC);
                x += w + 4 * k;
            }
            if (nk_input_mouse_clicked(in, NK_BUTTON_LEFT, r)) { if (i == 0) want_quit = true; else screen = SC_MENU; }
        }
    }
    /* the bottom bar: the keys as keycaps, then Settings / Games and Quit */
    nk_fill_rect(cb, nk_rect(0, H - 64 * k, (float)W, 64 * k), 0, C_DARK);
    nk_fill_rect(cb, nk_rect(0, H - 64 * k, (float)W, 1), 0, C_LINE);
    if (screen == SC_MENU || screen == SC_SETTINGS) {
        const float ky = H - 48 * k;
        float kx = pad;
        if (screen == SC_MENU) {
            kx = keyhint(cb, kx, ky, k, "Arrows|D-pad", "Choose"); kx = keyhint(cb, kx, ky, k, "Enter|A", "Start"); kx = keyhint(cb, kx, ky, k, "F|X", fav[sel_game] ? "Not a favourite" : "Favourite");
            kx = keyhint(cb, kx, ky, k, "Esc|B", "Back"); keyhint(cb, kx, ky, k, "S|Y", "Settings");
        } else {
            kx = keyhint(cb, kx, ky, k, "Up|Down", "Choose"); kx = keyhint(cb, kx, ky, k, "Left|Right|Enter", "Change");
            keyhint(cb, kx, ky, k, "Esc|B", "Back");
        }
        const char *bt[2] = { screen == SC_MENU ? "Settings" : "Games", "Quit" };
        float bx = W - pad;
        for (int i = 1; i >= 0; i--) {
            const float bw = tw(f_mid, bt[i]) + 40 * k; bx -= bw;
            struct nk_rect r = nk_rect(bx, H - 56 * k, bw, 48 * k);
            const bool h = nk_input_is_mouse_hovering_rect(in, r) || bar == i;
            nk_fill_rect(cb, nk_rect(r.x - 1, r.y - 1, r.w + 2, r.h + 2), 8 * k, C_LINE);
            nk_fill_rect(cb, r, 8 * k, bar == i ? C_AMBER : h ? C_SEL : C_PANEL);   /* chosen with the keys / a pad: amber; hover: one surface step up */
            text(cb, f_mid, r.x + 20 * k, r.y + 9 * k, bt[i], bar == i ? C_DARK : h ? C_TEXT : C_SEC);
            if (nk_input_mouse_clicked(in, NK_BUTTON_LEFT, r)) { if (i == 1) screen = SC_QUIT; else screen = screen == SC_MENU ? SC_SETTINGS : SC_MENU, bar = -1; }
            bx -= 12 * k;
        }
    }
    if (message[0] && SDL_GetTicks64() < message_until) {                   /* a message: a raised box with a hairline */
        const float mw = tw(f_mid, message) + 48 * k;
        const struct nk_rect r = nk_rect((W - mw) / 2, H - 144 * k, mw, 52 * k);
        nk_fill_rect(cb, nk_rect(r.x - 1, r.y - 1, r.w + 2, r.h + 2), 10 * k, C_LINE);
        nk_fill_rect(cb, r, 10 * k, C_SEL);
        text_c(cb, f_mid, W / 2.0f, r.y + 11 * k, message, C_TEXT);
    }
    nk_end(ctx);
}

/* ---- MAIN --------------------------------------------------------------------------------------------------------------- */
static void fail_box(const char *msg)
{
#ifdef _WIN32
    MessageBoxA(NULL, msg, APP_NAME, MB_ICONERROR);
#else
    fprintf(stderr, APP_NAME ": %s\n", msg);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, APP_NAME, msg, NULL);
#endif
}
/* the GL context and everything drawn in it */
static SDL_GLContext gl_open(SDL_Window *w)
{
    SDL_GLContext gl = SDL_GL_CreateContext(w); SDL_GL_MakeCurrent(w, gl); SDL_GL_SetSwapInterval(1);
    ctx = nk_sdl_init(w);
    ctx->style.window.border = 0; ctx->style.window.padding = nk_vec2(0, 0);      /* the screen is drawn by hand: no window frame */
    ctx->style.window.fixed_background = nk_style_item_color(C_BG);
    int W, H; SDL_GetWindowSize(w, &W, &H); fonts((float)H);
    memset(covs, 0, sizeof covs); ncovs = 0; load_pictures();
    seen_at = SDL_GetTicks64() + 2000;
    return gl;
}
/* into launcher.log, at the start and after each game: is the drawn picture on the screen? (a black one looks fine from in here) */
static void screen_seen(SDL_Window *w)
{
#ifdef _WIN32
    int x, y, W, H, drawn = 0, shown = 0; SDL_GetWindowPosition(w, &x, &y); SDL_GetWindowSize(w, &W, &H);
    HDC sc = GetDC(NULL), dc = CreateCompatibleDC(sc); HBITMAP bm = CreateCompatibleBitmap(sc, W, H); HGDIOBJ was = SelectObject(dc, bm);
    const BOOL ok = BitBlt(dc, 0, 0, W, H, sc, x, y, SRCCOPY);             /* (one copy: GetPixel on the screen itself waits a frame each time) */
    glReadBuffer(GL_BACK);
    for (int i = 0; i < 400; i++) {
        const int px = W * (2 * (i % 20) + 1) / 40, py = H * (2 * (i / 20) + 1) / 40; unsigned char c[4] = { 0 };
        glReadPixels(px, H - 1 - py, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, c); const int lit = c[0] + c[1] + c[2] > 60; drawn += lit;
        const COLORREF q = GetPixel(dc, px, py); shown += lit && q != CLR_INVALID && abs(GetRValue(q) - c[0]) + abs(GetGValue(q) - c[1]) + abs(GetBValue(q) - c[2]) < 40;     /* (the same colour: behind an empty window the desktop is lit too) */
    }
    SelectObject(dc, was); DeleteObject(bm); DeleteDC(dc); ReleaseDC(NULL, sc);
    logm("the picture: %d of 400 points lit as drawn, %d of them on the screen%s", drawn, shown, !ok ? " (no copy of the screen)" : drawn > 20 && shown == 0 ? " -- NOT ON THE SCREEN" : "");
#else
    (void)w;
#endif
}
int main(int argc, char **argv)
{
#ifdef _WIN32
    GetModuleFileNameA(NULL, base, MAX_PATH);
    { char *s = strrchr(base, '\\'); if (s) s[1] = 0; }
#else
    { char *b = SDL_GetBasePath(); snprintf(base, sizeof base, "%s", b ? b : "./"); SDL_free(b); }   /* with a trailing '/' */
    signal(SIGCHLD, SIG_DFL);
#endif
    add_link_ways();                                                     /* before anything reads the ways (the settings, --list) */
    bool want_auto = false, roms_given = false;
    const char *shot = NULL; int shot_screen = SC_MENU, shot_game = 0, shot_focus = 0;   /* --shot FILE.bmp [menu|ways|settings] [game]: a picture of one screen */
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) {
            shot = argv[++i];
            if (i + 1 < argc && argv[i + 1][0] != '-') { i++; shot_screen = !strcmp(argv[i], "settings") || (gfx_page = !strcmp(argv[i], "graphics")) || (pad_page = !strcmp(argv[i], "pads") || (test_page = !strcmp(argv[i], "test"))) || (setup_page = !strcmp(argv[i], "setup")) || (look_page = !strcmp(argv[i], "look")) || (roms_page = !strcmp(argv[i], "roms")) ? SC_SETTINGS : !strcmp(argv[i], "quit") ? SC_QUIT : !strcmp(argv[i], "missing") ? SC_ROMS : SC_MENU; shot_focus = !strcmp(argv[i], "ways"); }
            if (i + 1 < argc && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '9') shot_game = atoi(argv[++i]);
            S.windowed = 2;
        }
        else if (!strcmp(argv[i], "--auto")) want_auto = true;
        else if (!strcmp(argv[i], "--window")) S.windowed = 2;
        else if (!strncmp(argv[i], "--roms=", 7) && argv[i][7]) {                              /* (RecompLauncher) the MAME zips' folder, or one of them */
#ifdef _WIN32
            wchar_t w[1024]; char u[1024]; MultiByteToWideChar(CP_ACP, 0, argv[i] + 7, -1, w, 1024); w[1023] = 0;
            { int n; LPWSTR *v = CommandLineToArgvW(GetCommandLineW(), &n); if (v && n == argc && !wcsncmp(v[i], L"--roms=", 7)) wcsncpy(w, v[i] + 7, 1023); if (v) LocalFree(v); }      /* (as typed: the ANSI one loses letters) */
            WideCharToMultiByte(CP_UTF8, 0, w, -1, u, sizeof u, NULL, NULL); roms_set(u);
#else
            roms_set(argv[i] + 7);
#endif
            roms_given = true;
        }
        else if (!strncmp(argv[i], "--game=", 7)) {                                          /* (RecompLauncher) straight into that game; closes with it */
            for (int g = 0; g < NGAMES; g++) if (!strcmp(games[g].id, argv[i] + 7)) only_game = g;
        }
        else if (!strcmp(argv[i], "--write-advanced") && i + 1 < argc) { write_advanced(argv[++i]); return 0; }
        else if (!strcmp(argv[i], "--list")) {
            for (int g = 0; g < NGAMES; g++) for (int m = 0; m < games[g].nmodes; m++) printf("%s:%d  %s - %s\n", games[g].id, m, games[g].name, games[g].m[m].label);
            return 0;
        }
    }
    { char p[MAX_PATH]; snprintf(p, sizeof p, "%slauncher.log", base); log_file = fopen(p, "a"); }
    const int forced_window = S.windowed == 2;
    static char pads_cfg[MAX_PATH]; snprintf(pads_cfg, sizeof pads_cfg, "%spads.cfg", base); g_eng_pad.path = pads_cfg;      /* the one file every game reads (engine/eng_stick.h) */
    cfg_load(); theme_apply(); if (!getenv("POLY_TEST_LOCAL")) tell_new();
    if (roms_given) cfg_save();                                          /* remembered: this launcher opened on its own finds them too */
    if (forced_window) S.windowed = 1;
    logm("---- " APP_NAME " started%s", want_auto ? " by Windows (--auto)" : "");
    if (S.auto_game >= 0 && !shot) run_key_set(true);   /* auto start on: the Windows entry points at this program (a renamed or moved package) */

    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "0");
#ifdef SDL_HINT_WINDOWS_DPI_AWARENESS                  /* (SDL 2.24 and later; Ubuntu 22.04 has 2.0.20) */
    SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");    /* real pixels on a scaled Windows desktop, as the games */
#endif
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) { fail_box(SDL_GetError()); return 1; }
    ws_load(); if (getenv("LAUNCHER_WHEELTEST")) { const int r = ws_selftest(); if (atoi(getenv("LAUNCHER_WHEELTEST")) != 2) { SDL_Quit(); return r; } }   /* (2: go on, to look at the pages with it) */
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_DisplayMode dm; SDL_GetDesktopDisplayMode(0, &dm);
    SDL_Window *win = SDL_CreateWindow(APP_NAME, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, shot ? 1600 : dm.w * 3 / 4, shot ? 900 : dm.h * 3 / 4,
                                       SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | (only_game >= 0 && !S.play_ways && !shot ? SDL_WINDOW_HIDDEN : 0));
    bool quiet = win && only_game >= 0 && !S.play_ways && !shot;         /* --game: the game is the first window there is; ours only if it is slow to come, or cannot start */
    if (!win) { fail_box(SDL_GetError()); return 1; }
    if (!shot && !quiet) { if (!S.windowed) screen_apply(win); screen_log(); }
    SDL_GLContext gl = gl_open(win); int W, H; SDL_GetWindowSize(win, &W, &H); int fonts_h = H;
#if SDL_VERSION_ATLEAST(2, 24, 0)
    if (shot && getenv("LAUNCHER_PAD")) {                                /* LAUNCHER_PAD=lx,ly,rx,ry: TEST, a virtual controller with its sticks there */
        int v[4] = { 0 }; sscanf(getenv("LAUNCHER_PAD"), "%d,%d,%d,%d", &v[0], &v[1], &v[2], &v[3]);
        SDL_VirtualJoystickDesc q; SDL_zero(q); q.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION; q.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
        q.naxes = SDL_CONTROLLER_AXIS_MAX; q.nbuttons = SDL_CONTROLLER_BUTTON_MAX; q.vendor_id = 0x045E; q.product_id = 0x028E; q.name = "Test controller";
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
        SDL_Joystick *j = SDL_JoystickOpen(SDL_JoystickAttachVirtualEx(&q)); for (int a = 0; a < 4 && j; a++) SDL_JoystickSetVirtualAxis(j, a, (Sint16)v[a]);
    }
#endif
    for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_IsGameController(i)) SDL_GameControllerOpen(i);
    if (!shot && !quiet) take_focus(win);           /* in front from the start: Windows keeps the taskbar over a full-screen window without the focus */

    order_make(); sel_game = last_game >= 0 ? last_game : order[0];
    if (want_auto && S.auto_game >= 0) { screen = SC_COUNTDOWN; count_until = SDL_GetTicks64() + (Uint64)S.delay * 1000; sel_game = S.auto_game; }
    else if (want_auto) logm("--auto, but no automatic start is set: the menu");
    if (only_game >= 0 && !shot) { sel_game = only_game; logm("--game=%s", games[only_game].id); if (S.play_ways) { const int g = only_game; only_game = -1; show_ways(g); } else start_mode(only_game, 0, false); }
    else if (first_run && !shot && !want_auto) { screen = SC_SETTINGS; setup_page = true; sel_set = UP_ROMS; }
    if (shot) { still = true; { const char *v = getenv("LAUNCHER_FADE"); if (v && sscanf(v, "%d:%f", &fade_from, &fade_at) != 2) fade_from = -1; }      /* LAUNCHER_FADE=<game>:<0..1>: TEST, that far into the change from it */
        screen = shot_screen; sel_game = shot_game % NGAMES; if (roms_page) finder_go(); if (screen == SC_ROMS && !roms_reported(sel_game, 0)) { lacking(&games[sel_game]); lack_game = sel_game; } focus = shot_focus;
        { const char *v = getenv("LAUNCHER_KEYS"); for (; v && *v; v++) act(*v == 'U' ? SDLK_UP : *v == 'D' ? SDLK_DOWN : *v == 'L' ? SDLK_LEFT : *v == 'R' ? SDLK_RIGHT : *v == 'F' ? SDLK_f : SDLK_ESCAPE, win); }   /* LAUNCHER_KEYS=RDDL: TEST, these arrows first */
    }
    Uint64 next_check = 0, gone_since = 0; int frames = 0;
    int pad_dir = 0; Uint64 pad_next = 0;                                /* a held pad direction repeats, like a held key */
    while (!want_quit) {
        SDL_Event e;
        nk_input_begin(ctx);
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) { if (screen != SC_RUNNING) want_quit = true; continue; }
            if (e.type == SDL_CONTROLLERDEVICEADDED) SDL_GameControllerOpen(e.cdevice.which);
            if (screen == SC_RUNNING) continue;                          /* the game has the screen */
            int key = 0;
            if (e.type == SDL_KEYDOWN) {
                key = e.key.keysym.sym;
                if (key == SDLK_KP_ENTER || key == SDLK_SPACE) key = SDLK_RETURN;
                if (key == SDLK_BACKSPACE) key = SDLK_ESCAPE;
                if (key == SDLK_F11 && !e.key.repeat) { S.windowed = !S.windowed; cfg_save(); screen_apply(win); key = 0; }   /* as in the games */
                if ((key == SDLK_s || key == SDLK_F1) && (screen == SC_MENU || screen == SC_SETTINGS)) { screen = screen == SC_MENU ? SC_SETTINGS : SC_MENU, bar = -1; key = 0; }
            } else if (test_page && e.type == SDL_CONTROLLERBUTTONDOWN) { ;
            } else if (e.type == SDL_CONTROLLERBUTTONDOWN && !ws_on()) {
                if (screen == SC_SETTINGS && setup_page && !pad_page) {      /* the check: what was pressed; on its own row only the direction pad moves on */
                    const char *nm = SDL_GameControllerName(SDL_GameControllerFromInstanceID(e.cbutton.which)), *bn = SDL_GameControllerGetStringForButton((SDL_GameControllerButton)e.cbutton.button);
                    snprintf(pad_seen, sizeof pad_seen, "%.40s: %s", nm ? nm : "Controller", bn ? bn : "a button");
                    if (sel_set == UP_PADS && (e.cbutton.button < SDL_CONTROLLER_BUTTON_DPAD_UP || e.cbutton.button > SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) continue;
                }
                switch (e.cbutton.button) {
                case SDL_CONTROLLER_BUTTON_DPAD_UP: key = SDLK_UP; break;        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: key = SDLK_DOWN; break;
                case SDL_CONTROLLER_BUTTON_DPAD_LEFT: key = SDLK_LEFT; break;    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: key = SDLK_RIGHT; break;
                case SDL_CONTROLLER_BUTTON_A: case SDL_CONTROLLER_BUTTON_START: key = SDLK_RETURN; break;
                case SDL_CONTROLLER_BUTTON_B: case SDL_CONTROLLER_BUTTON_BACK: key = SDLK_ESCAPE; break;
                case SDL_CONTROLLER_BUTTON_X: key = SDLK_f; break;
                case SDL_CONTROLLER_BUTTON_Y: if (screen == SC_MENU || screen == SC_SETTINGS) screen = screen == SC_MENU ? SC_SETTINGS : SC_MENU, bar = -1; break;
                }
                if (key == SDLK_UP || key == SDLK_DOWN || key == SDLK_LEFT || key == SDLK_RIGHT) { pad_dir = key; pad_next = SDL_GetTicks64() + 400; }
            } else if (e.type == SDL_CONTROLLERBUTTONUP) {
                const int b = e.cbutton.button;
                const int k = b == SDL_CONTROLLER_BUTTON_DPAD_UP ? SDLK_UP : b == SDL_CONTROLLER_BUTTON_DPAD_DOWN ? SDLK_DOWN
                            : b == SDL_CONTROLLER_BUTTON_DPAD_LEFT ? SDLK_LEFT : b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT ? SDLK_RIGHT : 0;
                if (k && k == pad_dir) pad_dir = 0;
            } else if (!test_page && !ws_on() && e.type == SDL_CONTROLLERAXISMOTION && SDL_JoystickGetType(SDL_JoystickFromInstanceID(e.caxis.which)) != SDL_JOYSTICK_TYPE_WHEEL && (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY || e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX)) {
                static int held[2];                                      /* the stick as a D-pad: once per push */
                const int a = e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY, v = e.caxis.value;
                SDL_GameController *sc = SDL_GameControllerFromInstanceID(e.caxis.which);
                if (sc && abs(v) > 20000 && abs(SDL_GameControllerGetAxis(sc, a ? SDL_CONTROLLER_AXIS_LEFTX : SDL_CONTROLLER_AXIS_LEFTY)) > abs(v)) continue;      /* the stick's main direction only */
                const int d = v > 20000 ? 1 : v < -20000 ? -1 : 0;
                const int was = held[a] ? (a ? (held[a] > 0 ? SDLK_DOWN : SDLK_UP) : (held[a] > 0 ? SDLK_RIGHT : SDLK_LEFT)) : 0;
                if (d && d != held[a]) { key = a ? (d > 0 ? SDLK_DOWN : SDLK_UP) : (d > 0 ? SDLK_RIGHT : SDLK_LEFT); pad_dir = key; pad_next = SDL_GetTicks64() + 400; }
                else if (!d && was == pad_dir) pad_dir = 0;
                held[a] = d;
            } else if (e.type == SDL_DROPFILE) { roms_set(e.drop.file); SDL_free(e.drop.file); cfg_save(); gfx_page = pad_page = look_page = false; if (screen == SC_ROMS) { start_mode(lack_game, lack_mode, false); continue; } finder_go(); screen = SC_SETTINGS; roms_page = true; sel_set = RP_DIR;      /* the ROMs folder, dropped here */
            } else if ((e.type == SDL_MOUSEBUTTONDOWN) && (screen == SC_COUNTDOWN || screen == SC_RESTART)) key = SDLK_ESCAPE;
            if (screen == SC_QUIT && key) { if (key == SDLK_RETURN) want_quit = true; else if (key == SDLK_ESCAPE) screen = SC_MENU; continue; }
            if (key && test_page) { if (key == SDLK_ESCAPE) test_close(); key = 0; }
            if (key && ws_on()) { if (key == SDLK_ESCAPE) ws_end("Stopped: nothing was changed"); else if (key == SDLK_RETURN) ws_next(NULL); key = 0; }
            if (key) act(key, win);
            if (!shot) nk_sdl_handle_event(&e);                               /* (--shot: no mouse, the picture shows the chosen row) */
        }
        nk_input_end(ctx);
        const Uint64 now = SDL_GetTicks64(); ws_poll(now); finder_poll();
        if (pad_dir && now >= pad_next) {                                /* held 0.4 s: then about 11 steps a second */
            if (screen == SC_MENU || screen == SC_SETTINGS) act(pad_dir, win); else pad_dir = 0;
            pad_next = now + 90;
        }
        if (quiet) {
            bool show = screen != SC_RUNNING;
#ifdef _WIN32
            HWND gw = show ? NULL : game_window();
            if (gw) { SetForegroundWindow(gw); quiet = false; } else if (!show) show = now - run_since > 2500;      /* (its first start unpacks the ROMs: "Starting ...") */
#endif
            if (show) { quiet = false; SDL_ShowWindow(win); if (!S.windowed) screen_apply(win); screen_log(); take_focus(win); }
        }
        if ((screen == SC_COUNTDOWN || screen == SC_RESTART) && now >= count_until) {
            logm("countdown over: starting %s - %s", games[S.auto_game].name, games[S.auto_game].m[S.auto_mode].label);
            start_mode(S.auto_game, S.auto_mode, true);
        } else if (screen == SC_RUNNING && SDL_GetWindowFlags(win) & SDL_WINDOW_SHOWN) {
#ifdef _WIN32
            HWND gw = game_window();                                     /* hide once the game's window is up, and give it the focus */
            if (gw || now - run_since > 20000) { if (gw) SetForegroundWindow(gw); SDL_HideWindow(win); }
#else
            if (now - run_since > 3000) SDL_HideWindow(win);              /* (no cross-program window lookup here: out of the way after 3 s) */
#endif
        }
        if (screen == SC_RUNNING) {                                      /* the watchdog: every second */
            if (now >= next_check) {
                next_check = now + 250;
                if (ours_running() || game_running(run_game)) gone_since = 0;
                else if (!gone_since) gone_since = now;
                else if (now - gone_since >= 1200) {                     /* gone for 1.2 s (a restart by the game itself starts the new copy before the old one ends) */
                    forget_procs(); gone_since = 0;
                    logm("%s has closed", games[run_game].name);
                    if (roms_reported(run_game, run_mode)) { seen_at = SDL_GetTicks64() + 2000; SDL_ShowWindow(win); take_focus(win); screen = SC_ROMS; if (*roms_dir && !finder_done) { finder_wait = true; finder_go(); } continue; }
                    { char p[MAX_PATH]; snprintf(p, sizeof p, "%sgames" PS "%s" PS WAYS_ASKED, base, games[run_game].folder);
                      if (file_exists(p)) { remove(p); only_game = -1; show_ways(run_game); seen_at = SDL_GetTicks64() + 2000; SDL_ShowWindow(win); if (!S.windowed) screen_apply(win); take_focus(win); continue; } }
                    if (only_game >= 0 && run_game == only_game) { want_quit = true; break; }
                    seen_at = SDL_GetTicks64() + 2000; take_focus(win);
                    if (auto_session && S.restart && S.auto_game >= 0) { screen = SC_RESTART; count_until = now + 5000; }
                    else screen = SC_MENU;
                }
            }
            if (!(SDL_GetWindowFlags(win) & SDL_WINDOW_SHOWN)) { SDL_Delay(100); continue; }   /* still shown: draw the Starting screen */
        }
        if (!shot) screen_follow(win);
        SDL_GetWindowSize(win, &W, &H);
        if (H != fonts_h && H > 100) { fonts((float)H); fonts_h = H; }
        draw(W, H, win);
        int dw, dh; SDL_GL_GetDrawableSize(win, &dw, &dh);
        glViewport(0, 0, dw, dh); glClearColor(C_BG.r / 255.0f, C_BG.g / 255.0f, C_BG.b / 255.0f, 1); glClear(GL_COLOR_BUFFER_BIT);
        nk_sdl_render(NK_ANTI_ALIASING_ON);
        if (shot && !finder_busy() && ++frames == 5) {                                     /* --shot: the picture of this screen, then close */
            SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, dw, dh, 24, SDL_PIXELFORMAT_RGB24);
            unsigned char *row = malloc((size_t)dw * 3);
            glPixelStorei(GL_PACK_ALIGNMENT, 1);
            for (int y = 0; y < dh; y++) { glReadPixels(0, dh - 1 - y, dw, 1, GL_RGB, GL_UNSIGNED_BYTE, row); memcpy((unsigned char *)s->pixels + y * s->pitch, row, (size_t)dw * 3); }
            SDL_SaveBMP(s, shot); SDL_FreeSurface(s); free(row);
            want_quit = true;
        }
        if (seen_at && !shot && now >= seen_at && screen != SC_RUNNING) { seen_at = 0; screen_seen(win); }
        SDL_GL_SwapWindow(win);
    }
    logm("closed");
    nk_sdl_shutdown(); SDL_GL_DeleteContext(gl); SDL_DestroyWindow(win); SDL_Quit();
    return 0;
}
