#!/bin/sh
# Wrap a staged tree (build-stage.sh) into a .deb.   build-deb.sh STAGE VERSION OUTDIR
# Build inside Ubuntu 22.04 (WSL on Windows: Ubuntu-22.04) so the package runs on Ubuntu 22.04+, Linux Mint 21+, LMDE 6 and Debian 12+
# (glibc 2.35 / SDL 2.0.20 baseline).
set -e
STAGE=$1; VER=$2; OUT=$3
DOC="$STAGE/usr/share/doc/namco-2x-systems"
[ -s "$STAGE/.games" ] || { echo "build-deb.sh: $STAGE has no games (run build-stage.sh first)"; exit 1; }
names=$(cut -d'|' -f8 "$STAGE/.games" | paste -sd, - | sed 's/,/, /g')
roms=$(cut -d'|' -f7,9 "$STAGE/.games" | while IFS='|' read -r data zips; do
    printf ' ~/.local/share/namco-2x-systems/%s/roms/ (%s)\n' "$data" "$(echo "$zips" | sed 's| |, |g; s|/| or |g')"; done)
rm -rf "$STAGE/DEBIAN"; install -d "$STAGE/DEBIAN"
cp "$DOC/LICENSE" "$DOC/copyright"                    # Debian looks for /usr/share/doc/PACKAGE/copyright
SIZE=$(du -sk --exclude=DEBIAN --exclude=.games "$STAGE" | cut -f1)
cat > "$STAGE/DEBIAN/control" <<CTL
Package: namco-2x-systems
Version: $VER
Section: games
Priority: optional
Architecture: amd64
Depends: libc6 (>= 2.34), libsdl2-2.0-0 (>= 2.0.20), zlib1g, libgl1, libopengl0
Recommends: zenity | kdialog, xdg-utils
Replaces: namco22
Conflicts: namco22
Provides: namco22
Installed-Size: $SIZE
Maintainer: PantaRei1983 <PantaRei1983@users.noreply.github.com>
Homepage: https://github.com/PantaRei1983/namco2x-decompile-custom
Description: decompiled Namco System 21 / 22 / 23 arcade engines (custom fork)
 Native, decompiled engines for the Namco arcade games $names.
 Rendered with OpenGL -- the namco2x-decompile-custom fork of spacestate1's
 namco22-decompile.
 .
 NO GAME DATA IS INCLUDED. After installing, put the MAME ROM sets in
$roms
 Folders from an older namco22 install (~/.local/share/namco22/) are used as they are.
 See /usr/share/doc/namco-2x-systems/README.txt.
CTL
{ echo '#!/bin/sh'; echo 'cat <<"NOTE"'; cat "$DOC/rom-note.txt"; echo 'NOTE'
  echo 'command -v update-desktop-database >/dev/null && update-desktop-database -q /usr/share/applications || true'
  echo 'command -v gtk-update-icon-cache >/dev/null && gtk-update-icon-cache -q -f /usr/share/icons/hicolor || true'
  echo 'exit 0'; } > "$STAGE/DEBIAN/postinst"
chmod 755 "$STAGE/DEBIAN/postinst"
mkdir -p "$OUT"
# the list of staged games is not part of the package
mv "$STAGE/.games" "$STAGE/../.games.$$"
dpkg-deb --root-owner-group -Zxz --build "$STAGE" "$OUT/namco-2x-systems_${VER}_amd64.deb"
mv "$STAGE/../.games.$$" "$STAGE/.games"
