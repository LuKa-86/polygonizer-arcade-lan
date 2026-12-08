#!/bin/bash
# THE LINUX RELEASE: every game of games.list built for Linux and packaged -- one AppImage per game (the Steam Deck and any 64-bit Linux),
# one .deb with all of them (Ubuntu 22.04+, Mint 21+, Debian 12+) and SHA256SUMS -- ready to attach to a GitHub release.
#
#   packaging/linux/release-linux.sh VERSION [SOURCE] [GAME ...]
#
#   VERSION   e.g. 0.11.0f2 (the .deb's version; starts with a digit)
#   SOURCE    the source tree to build from (default: the tree this script is in). Every game in it must have been built ONCE before
#             -- its extracted/ (the chips from your ROM zips) and, for the Ghidra ports, its gen/ are what the build reads -- so the
#             natural SOURCE is the tree you build the Windows version in. A Windows folder (/mnt/c/..., /mnt/d/...) is copied into
#             ~/n2x-linux-src first (without its build folders): compiling straight from a Windows disk is many times slower.
#   GAME      only these games (keys or folders of games.list: panic motoxgo tc2 ...); default all
#
# Run it in UBUNTU 22.04 -- on Windows: WSL, "wsl --install -d Ubuntu-22.04". Its glibc 2.35 is what makes the packages run on the
# Steam Deck and every newer distribution; a newer build system would make files the Deck cannot start. Once, in Ubuntu:
#   sudo apt install build-essential cmake ninja-build pkg-config python3 python3-numpy libsdl2-dev libgl-dev zlib1g-dev rsync file curl desktop-file-utils
# Environment: JOBS (default 2), HEAVY_JOBS (default 1), CLEAN (default 1: each game's build-linux/ deleted once packaged) -- see
# pkg/build-stage.sh; OUT (default release/linux-VERSION in the tree); STEPS (default "stage deb appimage").
# Output: OUT/*-x86_64.AppImage, OUT/namco-2x-systems_VERSION_amd64.deb, OUT/SHA256SUMS. Then, for example:
#   gh release upload v0.11.0f2 OUT/*.AppImage OUT/*.deb OUT/SHA256SUMS --repo PantaRei1983/namco2x-decompile-custom
# No game data goes into any package: the ROMs are read at build time only.
set -euo pipefail
VER=${1:?usage: packaging/linux/release-linux.sh VERSION [SOURCE] [GAME ...]}; shift
HERE=$(cd "$(dirname "$0")" && pwd); TOP=$(cd "$HERE/../.." && pwd)
SRC=$TOP
if [ $# -gt 0 ] && [ -d "$1" ]; then SRC=$(cd "$1" && pwd); shift; fi
STEPS=${STEPS:-stage deb appimage}
step() { case " $STEPS " in *" $1 "*) return 0 ;; esac; return 1; }
log() { printf '\n##### %s #####\n' "$*"; }

# the build system: Ubuntu 22.04's glibc, or say what a newer one means
glibc=$(ldd --version 2>/dev/null | head -1 | grep -o '[0-9]\+\.[0-9]\+$' || true)
case "$glibc" in
    2.3[0-5]) ;;
    *) echo "NOTE: this system has glibc $glibc. Built on Ubuntu 22.04 (glibc 2.35) the packages run everywhere, the Steam Deck included;"
       echo "      built here they need glibc $glibc or newer at least for SDL2 and the C library (the games pin what they can, PORTABLE=ON)." ;;
esac
for t in gcc cmake python3 pkg-config objdump; do command -v "$t" >/dev/null 2>&1 || { echo "'$t' is missing: see the apt line at the top of this script"; exit 1; }; done
pkg-config --exists sdl2 || { echo "SDL2 development files are missing (libsdl2-dev)"; exit 1; }

# a Windows tree: copied to the Linux disk first (the build reads and writes thousands of files)
case "$SRC" in
    /mnt/*)
        command -v rsync >/dev/null 2>&1 || { echo "rsync is missing (sudo apt install rsync)"; exit 1; }
        DEST=${LINUX_SRC:-$HOME/n2x-linux-src}
        log "copying $SRC to $DEST (without build folders and .git)"
        mkdir -p "$DEST"
        rsync -a --delete --exclude '.git/' --exclude 'build/' --exclude 'build-*/' --exclude 'build-win/' --exclude 'release/' \
              --exclude 'windows-release*' --exclude 'work/' "$SRC/" "$DEST/"
        # scripts saved with Windows line ends would not run
        find "$DEST" -name '*.sh' -type f -exec sed -i 's/\r$//' {} +
        SRC=$DEST ;;
esac
OUT=${OUT:-$SRC/release/linux-$VER}
STAGE=${STAGE_DIR:-$SRC/release/stage-linux}
mkdir -p "$OUT"; OUT=$(cd "$OUT" && pwd)

if step stage; then
    log "building the games (one at a time) into $STAGE"
    bash "$HERE/pkg/build-stage.sh" "$SRC" "$STAGE" "$@"
fi
if step deb; then
    log ".deb"
    command -v dpkg-deb >/dev/null 2>&1 && sh "$HERE/pkg/build-deb.sh" "$STAGE" "$VER" "$OUT" || echo "(no dpkg-deb on this system: .deb skipped)"
fi
if step appimage; then
    log "AppImages"
    command -v desktop-file-validate >/dev/null 2>&1 || { echo "desktop-file-validate is missing (appimagetool needs it): sudo apt install desktop-file-utils"; exit 1; }
    TOOL=${APPIMAGETOOL:-$HOME/.cache/namco-2x/appimagetool-x86_64.AppImage}
    if [ ! -x "$TOOL" ]; then
        mkdir -p "$(dirname "$TOOL")"
        echo "downloading appimagetool 1.9.0"
        curl -fL -o "$TOOL" https://github.com/AppImage/appimagetool/releases/download/1.9.0/appimagetool-x86_64.AppImage
        chmod 755 "$TOOL"
    fi
    # the AppImage runtime (the small program at the head of every AppImage): fetched here, because appimagetool's own download fails on
    # some networks ("server returned status code 618")
    RUNTIME=${APPIMAGE_RUNTIME:-$HOME/.cache/namco-2x/runtime-x86_64}
    if [ ! -s "$RUNTIME" ]; then
        mkdir -p "$(dirname "$RUNTIME")"
        echo "downloading the AppImage runtime"
        curl -fL -o "$RUNTIME.part" https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-x86_64 && mv "$RUNTIME.part" "$RUNTIME"
    fi
    APPIMAGE_RUNTIME="$RUNTIME" sh "$HERE/appimage/build-appimage.sh" "$STAGE" "$OUT" "$TOOL"
fi
log "checksums"
( cd "$OUT" && rm -f SHA256SUMS && sha256sum -- *.AppImage *.deb 2>/dev/null > SHA256SUMS || true; cat SHA256SUMS )
echo
echo "Done: $OUT"
ls -la "$OUT"
