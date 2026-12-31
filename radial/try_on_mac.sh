#!/bin/bash
# Opens your official FL Studio in Wine with the FruityStation radial menu on top.
set -u
here=$(cd "$(dirname "$0")" && pwd)
base="$HOME/FruityStation-Official"; wine=${WINE:-"$base/Wine Staging.app/Contents/Resources/wine/bin/wine"}
die() { echo "STOP: $*"; exit 1; }
cd "$HOME" || die "cannot open your home folder"
[ -x "$wine" ] || die "Wine 11.23 is not in $base. Run import/test_official.sh first."
fl=$(ls -d "$base/windows/drive_c/Program Files/Image-Line/"*/FL64.exe 2>/dev/null | tail -1)
[ -n "$fl" ] || die "FL Studio is not installed in $base/windows"
export WINEPREFIX="$base/windows" MVK_CONFIG_LOG_LEVEL=0 WINEDEBUG=fixme-all
run="$base/radial"; mkdir -p "$run" || die "cannot create $run"     # Wine may not write in Downloads
cp "$here/fruitystation-radial.exe" "$run/" || die "fruitystation-radial.exe is missing"
rm -f "$run/layout.txt"; [ ! -f "$here/layout.txt" ] || cp "$here/layout.txt" "$run/"
echo "Connect the controller first if you want to use one. Then:"
echo "  L1 or the \` key (above Tab): windows      R1 or the \\ key: actions"
echo "  R2 or the ] key: tools. A quick tap of R2 goes back to the last tool."
echo "  Turn off the orange piano-keys button at the top of FL Studio, or Record and the tools play notes instead."
echo "  Hold, aim, let go. Let go in the middle to cancel."
"$wine" "$run/fruitystation-radial.exe" > "$run/wine.log" 2>&1 &
helper=$!
"$wine" "$fl" >> "$run/fl.log" 2>&1
echo "FL Studio closed with exit code $?"
wait "$helper"
echo "---- radial menu log ----"
tr -d '\r' < "$run/fruitystation-radial.log" || echo "no log was written. See $run/wine.log"
