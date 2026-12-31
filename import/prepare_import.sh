#!/bin/bash
# Builds the PS5 import folder from the official FL Studio that test_official.sh installed, then
# tests it in a new, empty Wine setup. The installed copy is only read, and no license is copied.
set -u
replace=${1:-}   # --replace deletes the folders an earlier run of this script made
here=$(cd "$(dirname "$0")" && pwd)
base=${FS_BASE:-"$HOME/FruityStation-Official"}
src="$base/windows/drive_c/Program Files/Image-Line"
wine=${WINE:-"$base/Wine Staging.app/Contents/Resources/wine/bin/wine"}
out=${FS_OUT:-"$HOME/Desktop/FruityStation-Import"}
prefix="$base/import-test"
log="$base/import-test.log"
die() { echo "STOP: $*"; exit 1; }
cd "$HOME" || die "cannot open your home folder"   # the starting folder may be blocked by macOS
[ -d "$src" ] || die "no official FL Studio in $base. Run test_official.sh first."
[ -x "$wine" ] || die "Wine 11.23 is not in $base. Run test_official.sh first."
fl=$(cd "$src" && find . -maxdepth 2 -name FL64.exe | sed 's|^\./||' | sort | tail -1)
[ -n "$fl" ] || die "FL64.exe was not found in $src"
if [ "$replace" = --replace ]; then
  if [ -f "$out/fruitystation-setup.exe" ]; then rm -rf "$out"; fi
  if [ -f "$prefix/system.reg" ]; then rm -rf "$prefix"; fi
fi
[ ! -e "$out" ] || die "$out already exists. Rename it, or run this again with --replace."
[ ! -e "$prefix" ] || die "$prefix already exists. Run this again with --replace."
paths() { # file, letter for the 64-bit view, letter for the 32-bit view
  awk -v a="$2" -v w="$3" '
    /^\[/ { on = 0
            if ($0 ~ /^\[Software..Image-Line..Shared..Paths\]/) { on = 1; id = a }
            if (w != "" && $0 ~ /^\[Software..Wow6432Node..Image-Line..Shared..Paths\]/) { on = 1; id = w }
            next }
    on && /^"/ { gsub(/\\\\/, "/"); n = index($0, "\"=\""); if (!n) next
            name = substr($0, 2, n - 2); val = substr($0, n + 3); sub(/"[^"]*$/, "", val)
            root = "C:/Program Files/Image-Line"
            if (substr(val, 1, length(root)) != root) next
            rel = substr(val, length(root) + 2); gsub(/\//, "\\", rel)
            print id "|" name "|" rel }' "$1"
}
echo "1/4 Copying $(dirname "$fl") (this can take a few minutes)"
mkdir -p "$out" || die "cannot create $out"
for d in "$src"/*/; do d=${d%/}
  cp -cR "$d" "$out/" 2>/dev/null || cp -R "$d" "$out/" || die "could not copy $(basename "$d")"
done
cp "$here/fruitystation-setup.exe" "$out/" || die "fruitystation-setup.exe is missing"
cp -R "$here/fruitystation-fonts" "$out/" || die "fruitystation-fonts is missing"
{ paths "$base/windows/system.reg" M W; paths "$base/windows/user.reg" U ""; } | sort -u > "$out/fruitystation-paths.txt"
[ -s "$out/fruitystation-paths.txt" ] || die "no FL Studio folder paths in the registry of $base/windows"
find "$out" -name .DS_Store -delete
links=$(find "$out" -type l | wc -l | tr -d ' ')
[ "$links" = 0 ] || echo "WARNING: $links links found. Playden refuses folders with links."
echo "    Size: $(du -sh "$out" | cut -f1)"
if [ -n "${FS_INSTALL_ONLY:-}" ]; then exit 0; fi
export WINEPREFIX="$prefix" MVK_CONFIG_LOG_LEVEL=0 WINEDEBUG=fixme-all
echo "2/4 Creating an empty Windows setup"
"$wine" wineboot --init > "$log" 2>&1
echo "3/4 Writing the folder paths"
"$wine" "$out/fruitystation-setup.exe" --quiet >> "$log" 2>&1
tr -d '\r' < "$out/fruitystation-setup.log" 2>/dev/null || die "the setup program left no log. See $log"
grep -q "RESULT: ok" "$out/fruitystation-setup.log" || die "the setup program failed"
echo "4/4 Opening FL Studio. Trial mode is expected. Close it when you have finished testing."
"$wine" "$out/$fl" >> "$log" 2>&1
echo "FL Studio closed with exit code $?"
echo "Log: $log"
