#!/bin/bash
# Usage: bash test_official.sh "/path/to/official FL Studio Windows installer.exe"
# Installs the official FL Studio into its own new Wine setup, using a separate copy of Wine 11.23.
# Your existing Wine app and ~/.wine are not touched.
set -u
installer=${1:-}
base=${FS_BASE:-"$HOME/FruityStation-Official"}
url=https://github.com/Gcenx/macOS_Wine_builds/releases/download/11.23/wine-staging-11.23-macos-x64.tar.xz
sum=a0ed1eb91bdb90e255c62c4ad60521ac4b7b88bbb8759775c61d8921ef5eed63
die() { echo "STOP: $*"; exit 1; }
[ -f "$installer" ] || die "give the path of the FL Studio Windows installer (.exe)"
[ "$(head -c 2 "$installer")" = MZ ] || die "that is not a Windows installer. The Mac .dmg will not work."
case $installer in /*) ;; *) installer="$PWD/$installer" ;; esac
cd "$HOME" || die "cannot open your home folder"   # the starting folder may be blocked by macOS
mkdir -p "$base" || die "cannot create $base"
wine=${WINE:-"$base/Wine Staging.app/Contents/Resources/wine/bin/wine"}
if [ ! -x "$wine" ]; then
  echo "1/3 Downloading Wine 11.23"
  curl -fL --progress-bar -o "$base/wine.tar.xz" "$url" || die "download failed"
  got=$(shasum -a 256 "$base/wine.tar.xz" | cut -d' ' -f1)
  [ "$got" = "$sum" ] || die "the Wine download does not match its published checksum"
  tar -xJf "$base/wine.tar.xz" -C "$base" || die "could not unpack Wine"
  rm -f "$base/wine.tar.xz"
  [ -x "$wine" ] || die "Wine was not where expected inside the download"
fi
export WINEPREFIX="$base/windows" MVK_CONFIG_LOG_LEVEL=0 WINEDEBUG=fixme-all
log="$base/test.log"
"$wine" --version || die "Wine 11.23 did not start"
find_fl() { find "$WINEPREFIX/drive_c/Program Files/Image-Line" -maxdepth 2 -name FL64.exe 2>/dev/null | head -1; }
fl=$(find_fl)
if [ -z "$fl" ]; then
  echo "2/3 Running the installer. Keep the default folders, and do not start FL Studio from it."
  "$wine" "$installer" >> "$log" 2>&1
  fl=$(find_fl)
fi
[ -n "$fl" ] || die "FL64.exe was not installed. See $log"
if [ -n "${FS_INSTALL_ONLY:-}" ]; then echo "3/3 Installed: $(basename "$(dirname "$fl")")"; exit 0; fi
echo "3/3 Opening $fl"
"$wine" "$fl" >> "$log" 2>&1
echo "FL Studio closed with exit code $?"
grep -iE '80096004|wintrust|unhandled|c0000135' "$log" | tail -5
echo "Log: $log"
