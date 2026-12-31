#!/bin/bash
# FruityStation installer for the Mac: takes your own FL Studio Windows installer and puts FruityStation on your PS5.
# usage: bash install.sh ["/path/to/flstudio installer.exe"] [PS5 address]
set -u
here=$(cd "$(dirname "$0")" && pwd); exe=${1:-}; ip=${2:-}; export FS_INSTALL_ONLY=1
die() { echo; echo "STOP: $*"; exit 1; }
say() { echo; echo "== $*"; }
clean() { local p=$1; p=${p#"${p%%[![:space:]]*}"}; p=${p%"${p##*[![:space:]]}"}; p=${p#[\'\"]}; p=${p%[\'\"]}; printf '%s' "$p" | sed 's/\\\(.\)/\1/g'; }
echo "FruityStation $(cat "$here/VERSION") - unofficial, not affiliated with Sony or Image-Line"
echo "You need: a jailbroken PS5 with an FTP payload running, the official FL Studio from image-line.com (the free trial works too), and about 15 GB free on this Mac."
[ "$(uname)" = Darwin ] || [ -n "${FS_ANY_SYSTEM:-}" ] || die "this installer is for the Mac. The README lists the separate steps."
python3 -c 1 2> /dev/null || die "Python 3 is missing. Run: xcode-select --install    and start this again."
if [ "$(uname -m)" = arm64 ] && ! arch -x86_64 /usr/bin/true 2> /dev/null; then die "Rosetta is missing. Run: softwareupdate --install-rosetta    and start this again."; fi
free=$(df -g "$HOME" 2> /dev/null | awk 'NR==2 {print $4}'); [ -z "$free" ] || [ "$free" -ge 12 ] || die "only $free GB free on this Mac. Make room for about 15 GB."
[ -f "$here/app/runtime/crypt32/SHA256SUMS" ] || ls -d "$HOME"/Downloads/fruitystation-crypt32* > /dev/null 2>&1 || die "since 0.7.0 no Mac is needed: get FAKE20260.zip from the Releases page (see the README). This old way needs the crypt32 module from the 0.6.5 release."
fl="$HOME/FruityStation-Official/windows/drive_c/Program Files/Image-Line"
if [ -n "$(find "$fl" -maxdepth 2 -name FL64.exe 2> /dev/null | head -1)" ]; then say "1/4 FL Studio is already installed on this Mac for FruityStation"
else
  if [ -z "$exe" ]; then
    echo; echo "Get the WINDOWS installer from image-line.com (official copies only), then drag it into this window and press Return:"
    read -r exe; fi
  exe=$(clean "$exe"); [ -f "$exe" ] || die "that file was not found: $exe"
  say "1/4 Installing FL Studio. Keep the default folders. When it finishes, untick starting FL Studio."
  bash "$here/import/test_official.sh" "$exe" || die "FL Studio was not installed"
fi
say "2/4 Collecting FL Studio's files"
if [ -f "$HOME/Desktop/FruityStation-Import/fruitystation-paths.txt" ]; then echo "already done"; else bash "$here/import/prepare_import.sh" --replace || die "the files could not be collected"; fi
say "3/4 Building the PS5 app"
if [ -f "$HOME/Desktop/FruityStation-PS5/.fruitystation-complete" ] && [ "$(cat "$HOME/Desktop/FruityStation-PS5/.fruitystation-complete")" = "$(cat "$here/VERSION")" ]; then echo "already done"
else python3 "$here/app/make_app.py" --replace || die "the app could not be built"; cp "$here/VERSION" "$HOME/Desktop/FruityStation-PS5/.fruitystation-complete"; fi
say "4/4 Copying to the PS5"
if [ -z "$ip" ]; then echo "The PS5's address is in Settings > Network > View Connection Status, for example 192.168.1.50."; printf "PS5 address: "; read -r ip; fi
ip=$(clean "$ip"); port=2121; case $ip in *:*) port=${ip##*:}; ip=${ip%%:*} ;; esac
python3 "$here/app/send_to_ps5.py" "$ip" "$port" || exit 1
echo
echo "FruityStation should appear on the PS5's home screen in a minute (ShadowMountPlus adds it)."
echo "FL Studio starts in trial mode: every feature works, but it cannot reopen a saved project."
echo "Have a license? Sign in on the PS5. There are no license files to copy:"
echo "  1. Press Start, then Help > Unlock FL Studio > Unlock with account."
echo "  2. Type your Image-Line email and password (two-finger touchpad press: PS5 keyboard), then the code from your email."
echo "  3. Choose not to restart yet. Press the touchpad, pick Close FL Studio, and open FruityStation again."
echo "Then set the audio buffer to 512 in Settings > Audio."
