#!/bin/bash
# Put together the Arcade LAN package (the folder copied to every cabinet PC) from the builds, in MSYS2 MINGW64:
#
#   tools/make_arcade_kit.sh <package folder> [<folder with your MAME zips>]
#
#   <package>\
#     Polygonizer.exe        the launcher (launcher/): pick a game and how to play it; auto start
#     READ ME.txt
#     games\<Game>\                   <Name>.exe or <Name>-LAN.exe, picture.bmp, roms\ (that game's zips), its settings
#     advanced\                       a .bat for every way to play (the launcher's buttons, for scripts and shortcuts)
#     mesa\                           optional: Mesa's opengl32.dll + libgallium_wgl.dll for a PC without an OpenGL driver
#
# Builds used (a missing one is left out): tokyowar/build/tw.exe, raverace/build/rr.exe, tc2/build/tc2.exe,
# cybrcycc/build/cc.exe, alpiner/build/al.exe, alpinr2/build/a2.exe, cybsled/build/cs21.exe, launcher/build/"Polygonizer.exe".
# The zips are never part of this repository: with a zips folder each game's are copied into its roms\ (every game unpacks
# its own zips on its first start).
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KIT="${1:?usage: tools/make_arcade_kit.sh <package folder> [<folder with your MAME zips>]}"
ZIPS="$2"
STRIP="$(command -v strip || true)"
case "$(uname -s)" in MINGW*|MSYS*|CYGWIN*) X=.exe ;; *) X= ;; esac   # Linux / macOS: the same package, programs without ".exe"
PYFIX=""; [ -n "$X" ] && PYFIX="$(command -v python3 || command -v python || true)"   # Windows: strip stamps the time in; tools/release/pe_fixed_stamp.py puts a fixed one back (the same file every build)
fixstamp() { [ -n "$PYFIX" ] && "$PYFIX" "$ROOT/tools/release/pe_fixed_stamp.py" "$1" >/dev/null; true; }
mkdir -p "$KIT/games"

# game folder | program in the package | build | zips it needs (space separated)
# "+": a companion set, used when it is there (MAME keeps an I/O board's or a parent's chips in it; other collections put them in the game's own zip)
GAMES=(
  "Tokyo Wars|TokyoWars-LAN.exe|tokyowar/build/tw.exe|tokyowar.zip|tokyowar"
  "Rave Racer|RaveRacer-LAN.exe|raverace/build/rr.exe|raverace.zip +namcoc74.zip|raverace"
  "Ace Driver|AceDriver-LAN.exe|acedriver/build/ad.exe|acedrive.zip +namcoc74.zip|acedrive"
  "Ace Driver Victory Lap|VictoryLap-LAN.exe|victlap/build/vl.exe|victlap.zip +namcoc74.zip|victlap"
  "Time Crisis II|TimeCrisis2-LAN.exe|tc2/build/tc2.exe|timecrs2.zip +namco_tssio.zip|timecrs2"
  "Cyber Cycles|CyberCycles-LAN.exe|cybrcycc/build/cc.exe|cybrcycc.zip|cybrcycc"
  "Cyber Commando|CyberCommando-LAN.exe|cybrcomm/build/cc.exe|cybrcomm.zip +namcoc74.zip|cybrcomm"
  "Armadillo Racing|ArmadilloRacing-LAN.exe|adillor/build/am.exe|adillor.zip|adillor"
  "Alpine Racer|AlpineRacer.exe|alpiner/build/al.exe|alpinerjc.zip +alpinerd.zip|alpiner"
  "Alpine Racer 2|AlpineRacer2-LAN.exe|alpinr2/build/a2.exe|alpinr2a.zip +alpinr2b.zip|alpinr2"
  "Alpine Surfer|AlpineSurfer.exe|alpines/build/af.exe|alpines.zip|alpines"
  "Air Combat 22|AirCombat22.exe|airco22/build/ac.exe|airco22b.zip|airco22"
  "Aqua Jet|AquaJet.exe|aquajet/build/aj.exe|aquajet.zip|aquajet"
  "Cyber Sled|CyberSled-LAN.exe|cybsled/build/cs21.exe|cybsled.zip +namcoc67.zip +namcoc68.zip|cybsled"
  "Gunmen Wars|GunmenWars-LAN.exe|gunwars/build/gunwars.exe|gunwars.zip +namco_asca5.zip|gunwars"
  "Rapid River|RapidRiver.exe|rapidrvr/build/rapidrvr.exe|rapidrvr.zip +namco_asca1.zip|rapidrvr"
  "Final Furlong|FinalFurlong-LAN.exe|finfurl/build/finfurl.exe|finfurl.zip +namco_asca1.zip|finfurl"
  "Final Furlong 2|FinalFurlong2-LAN.exe|finfurl2/build/finfurl2.exe|finfurl2.zip +namco_asca3a.zip|finfurl2"
  "Angler King|AnglerKing.exe|aking/build/aking.exe|aking.zip +namco_fca10.zip|aking"
  "Motocross Go|MotocrossGo.exe|motoxgo/build/motoxgo.exe|motoxgo.zip +namco_asca3a.zip|motoxgo"
  "500 GP|500GP.exe|500gp/build/500gp.exe|500gp.zip +namco_fca10.zip|500gp"
  "Ridge Racer|RidgeRacer.exe|ridgerac/build/rg.exe|ridgerac.zip +namcoc74.zip|ridgerac"
  "Ridge Racer 2|RidgeRacer2.exe|ridgera2/build/r2.exe|ridgera2.zip +namcoc74.zip|ridgera2"
  "Panic Park|PanicPark.exe|panicprk/build/panicprk.exe|panicprk.zip +namco_asca3a.zip|panicprk"
  "Downhill Bikers|DownhillBikers.exe|downhill/build/downhill.exe|downhill.zip +namco_asca3.zip|downhill"
  "Race On|RaceOn.exe|raceon/build/raceon.exe|raceon.zip +namco_asca5.zip|raceon"
  "Starblade|Starblade.exe|starblad/build/cs21.exe|starblad.zip +namcoc67.zip +namcoc68.zip|starblad"
  "Solvalou|Solvalou.exe|solvalou/build/cs21.exe|solvalou.zip +namcoc67.zip +namcoc68.zip|solvalou"
  "Air Combat|AirCombat.exe|aircomb/build/cs21.exe|aircomb.zip +namcoc67.zip +namcoc68.zip|aircomb"
  "Driver's Eyes|DriversEyes.exe|driveyes/build/cs21.exe|driveyes.zip +namcoc68.zip|driveyes"
  "Winning Run|WinningRun.exe|winrun/build-winrun/cs21.exe|winrun.zip +namcoc65.zip|winrun"
  "Winning Run Suzuka GP|WinningRunSuzukaGP-LAN.exe|winrun/build-winrungp/cs21.exe|winrungp.zip +namcoc65.zip|winrungp"
  "Winning Run 91|WinningRun91-LAN.exe|winrun/build-winrun91/cs21.exe|winrun91.zip +namcoc65.zip|winrun91"
  # the original author's own programs, unchanged (single-cabinet games): from their Windows release, unpacked at $AUTHOR_RELEASE
  "Crisis Zone|CrisisZone.exe|crszone/build/crszone.exe|crszone.zip +namco_csz1.zip|crszone"
  "Dirt Dash|DirtDash.exe|dirtdash/build/dd.exe|dirtdash.zip|dirtdash"
  "Prop Cycle|PropCycle.exe|build/propcycl.exe|propcycl.zip|propcycl"
  "Time Crisis|TimeCrisis.exe|timecris/build/tc.exe|timecris.zip|timecris"
)
AUTHOR_RELEASE="${AUTHOR_RELEASE:-$ROOT/../download-0.9.3/windows-release}"   # windows-release-<ver>.zip from github.com/spacestate1/namco22-decompile
for g in "${GAMES[@]}"; do
    IFS='|' read -r folder exe build zips pic <<< "$g"
    [ -z "$X" ] && { exe="${exe%.exe}"; build="${build%.exe}"; }
    src="$ROOT/$build"; [ "${build#@}" != "$build" ] && src="$AUTHOR_RELEASE/${build#@}"   # @: the author's release
    if [ ! -f "$src" ]; then echo "  $folder: no $src (left out)"; continue; fi
    d="$KIT/games/$folder"; mkdir -p "$d"
    cp "$src" "$d/$exe"; [ -n "$STRIP" ] && [ "$src" = "$ROOT/$build" ] && ( cd "$d" && "$STRIP" "$exe" && fixstamp "$exe" )   # (from inside: MSYS does not translate a path with an apostrophe, Driver's Eyes)
      # (ours: the debug symbols are 5-8x the program)
    [ "$folder" = "Prop Cycle" ] && [ -d "$AUTHOR_RELEASE/mesa" ] && cp -r "$AUTHOR_RELEASE/mesa" "$d/"           # its software OpenGL, for a PC without a graphics driver
    # Starblade: its settings, gun calibrated, 1 coin 1 credit -- the program drops a coin on START, so it plays free AND shows its attract
    # mode (the game's own FREE PLAY never leaves the title). Made headless: starblad/build/freeplay.nv; never over a cabinet's own
    [ "$folder" = "Starblade" ] && [ -f "$ROOT/starblad/build/freeplay.nv" ] && [ ! -f "$d/sb21.nv" ] && cp "$ROOT/starblad/build/freeplay.nv" "$d/sb21.nv"
    [ "$folder" = "Starblade" ] && [ -n "$X" ] && cp "$ROOT/packaging/starblade/Jump to crash.bat" "$d/"   # replays crash.rec to 10 s before the crash
    [ "$folder" = "Angler King" ] && cp "$ROOT/aking/aking_subtitles.txt" "$d/"   # its English subtitles (read beside the program)
    [ "$folder" = "Crisis Zone" ] && [ -d "$AUTHOR_RELEASE/hotr" ] && mkdir -p "$d/hotr" && cp "$AUTHOR_RELEASE/hotr/README.txt" "$AUTHOR_RELEASE/hotr/crszone.txt" "$d/hotr/"   # gun recoil (Hook of the Reaper)
    cp "$ROOT/launcher/pictures/$pic.bmp" "$d/picture.bmp"
    [ -f "$ROOT/launcher/pictures/${pic}_logo.bmp" ] && cp "$ROOT/launcher/pictures/${pic}_logo.bmp" "$d/logo.bmp"   # its title logo (32-bit, alpha), beside the picture
    if [ -n "$zips" ]; then mkdir -p "$d/roms"; printf '%s\n' $zips > "$d/roms/needed.txt"; fi   # (needed.txt: the launcher's --roms=DIR)
    have=""
    for z in $zips; do z="${z#+}"
        if [ -n "$ZIPS" ] && [ -f "$ZIPS/$z" ]; then cp "$ZIPS/$z" "$d/roms/"; have="$have $z"; fi
    done
    if [ "$folder" = "Time Crisis II" ]; then           # (it unpacks roms\timecrs2.zip into extracted\ itself on its first start)
        [ -f "$d/tc2_link.cfg" ] || printf '%s\r\n' "# Time Crisis II twin-cabinet link. The launcher sets the side (left / right)." \
            "# address: auto finds the other cabinet on the network by itself; or the other PC's address. port: the same on both PCs." \
            "link=off" "side=left" "address=auto" "port=23000" "wait=60" "lights=bottom-left" "record=on" > "$d/tc2_link.cfg"
    fi
    echo "  $folder: $exe${have:+, roms:$have}"
done

L="$ROOT/launcher/build/Polygonizer$X"
if [ -f "$L" ]; then
    cp "$L" "$KIT/"; [ -n "$STRIP" ] && "$STRIP" "$KIT/Polygonizer$X" && fixstamp "$KIT/Polygonizer$X"
    rm -rf "$KIT/advanced"
    if [ -n "$X" ]; then "$KIT/Polygonizer.exe" --write-advanced "$(cygpath -w "$KIT/advanced")"; else "$KIT/Polygonizer" --write-advanced "$KIT/advanced"; fi
    cp "$ROOT/packaging/arcade-lan-kit/romlist.txt" "$KIT/advanced/"      # the launcher knows ROM files by checksum from it (launcher/src/rom_finder.h)
    echo "  launcher + advanced/ ($(ls "$KIT/advanced" | wc -l) files)"
else
    echo "  (no launcher build: launcher/build/Polygonizer$X)"
fi
cp "$ROOT/packaging/arcade-lan-kit/READ ME.txt" "$KIT/"
cp "$ROOT/packaging/arcade-lan-kit/recomplauncher.json" "$KIT/"   # Recomp Launcher (recomplauncher.com): how it starts the package
mkdir -p "$KIT/licences"                                              # the libraries inside the programs that ask for their notice to travel along
cp "$ROOT/third_party/rl_achievements/LICENSE" "$KIT/licences/Recomp Achievements.txt"
cp "$ROOT/third_party/rl_achievements/third_party/rcheevos/LICENSE" "$KIT/licences/rcheevos.txt"
cp "$ROOT/third_party/rl_achievements/third_party/cjson/LICENSE" "$KIT/licences/cJSON.txt"
if [ -n "$X" ]; then
    cp "$ROOT/packaging/arcade-lan-kit/Allow through firewall.bat" "$KIT/"   # one Windows Firewall rule per program, run once as administrator
    mkdir -p "$KIT/LAN test"; cp "$ROOT/packaging/arcade-lan-kit/LAN test"/* "$KIT/LAN test/"   # link tests on several real PCs (copied over: never wipes the results folder)
else
    cp "$ROOT/packaging/arcade-lan-kit/READ ME FIRST - Linux and macOS.txt" "$KIT/"
fi
echo "Package ready: $KIT"
[ -n "$ZIPS" ] || echo "Put each game's MAME zips in games\\<Game>\\roms (see READ ME.txt)."
