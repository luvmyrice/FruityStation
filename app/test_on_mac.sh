#!/bin/bash
# Opens the FL Studio in the finished PS5 package with your Mac's Wine, in a separate copy.
# This checks the files and folder paths. It does not show how anything behaves on a PS5.
set -u
base="$HOME/FruityStation-Official"; wine=${WINE:-"$base/Wine Staging.app/Contents/Resources/wine/bin/wine"}
src=${1:-"$HOME/Desktop/FruityStation-PS5"}/fruitystation/prefixes/fl-studio; copy="$base/ps5-package-test"
die() { echo "STOP: $*"; exit 1; }
cd "$HOME" || die "cannot open your home folder"
[ -x "$wine" ] || die "Wine 11.23 is not in $base"
[ -f "$src/system.reg" ] || die "no finished package at $src"
fl=$(ls -d "$src/drive_c/Program Files/Image-Line/"*/FL64.exe 2>/dev/null | tail -1); [ -n "$fl" ] || die "no FL Studio in the package"
[ ! -e "$copy" ] || { WINEPREFIX="$copy" "$(dirname "$wine")/wineserver" -k 2>/dev/null; sleep 2; }   # an earlier test may still be running
if [ -e "$copy" ]; then [ -f "$copy/.fruitystation-test" ] || die "$copy exists and is not a test copy"; rm -rf "$copy"; fi
cp -cR "$src" "$copy" 2>/dev/null || cp -R "$src" "$copy" || die "could not copy the package"
touch "$copy/.fruitystation-test"; rm -f "$copy/dosdevices/.pw-symlinks"
ln -s ../drive_c "$copy/dosdevices/c:"; ln -s / "$copy/dosdevices/z:"
# The package names three things that only the PS5 app has. The copy gets your Mac's own instead.
swap() { sed "$2" "$copy/$1" > "$copy/$1.new" && mv "$copy/$1.new" "$copy/$1" || die "could not adjust $1"; }
swap user.reg '/^"Audio"="ps5"$/d'                          # sound driver
swap system.reg 's/^@="wowprospero.dll"$/@="wow64cpu.dll"/'  # 32-bit support
export WINEDLLOVERRIDES="d3d8,d3d9,d3d10core,d3d11,dxgi=b;mscoree,mshtml="   # graphics; and no .NET question
export WINEPREFIX="$copy" MVK_CONFIG_LOG_LEVEL=0 WINEDEBUG=fixme-all; log="$base/ps5-package-test.log"
echo "Preparing the test copy"; "$wine" wineboot -u > "$log" 2>&1
"$wine" reg query 'HKLM\Software\Image-Line\Shared\Paths' 2>>"$log" | tr -d '\r'
echo "Opening FL Studio. Trial mode is expected. Close it when you have finished."
"$wine" "$copy/${fl#"$src/"}" >> "$log" 2>&1; echo "FL Studio closed with exit code $?. Log: $log"
