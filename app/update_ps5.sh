#!/bin/bash
# Sends FruityStation's own files to a PS5 that already has the package: the app, the display module and the
# controller buttons. FL Studio, your license and your projects are not touched.
# usage: update_ps5.sh <PS5 address> [FTP port] [--old-display]
#   --old-display puts back the display module from before 0.5.0, if FL Studio no longer opens.
set -u
here=$(cd "$(dirname "$0")" && pwd); title=FAKE20260; ip=; port=2121; old=0
for a in "$@"; do case $a in --old-display) old=1 ;; *[!0-9]*) ip=$a ;; *) port=$a ;; esac; done
[ -n "$ip" ] || { echo "usage: bash $0 <PS5 address>"; exit 1; }
root="ftp://$ip:$port"; pack="$HOME/Desktop/FruityStation-PS5"; keep="$HOME/Desktop/FruityStation-backup"
app="/data/homebrew/$title"; display="win/wine/lib/wine/x86_64-unix/win32u.prx"; profile="/data/fruitystation/profiles/fl-studio.profile"
first=36e83666e04296b86cf1bb097050a27232a037459395e9c690470a37eab82664
curl -sf -m 15 "$root$app/" > /dev/null || { echo "STOP: could not open $app on $ip. Is FTP running on the PS5?"; exit 1; }
sum() { shasum -a 256 2>/dev/null | cut -d' ' -f1; }
send() {   # file on the Mac, path on the PS5
  local want mode=755; want=$(sum < "$1"); case $2 in *.profile) mode=666 ;; esac
  # The app made the profile itself after a setup, and the FTP server may not write over it: delete it first,
  # once a copy next to it has arrived.
  if ! curl -sf -m 120 -T "$1" -Q "-SITE CHMOD $mode $2" "$root$2" &&
     ! { [ $mode = 666 ] && curl -sf -m 60 -T "$1" -Q "-DELE $2" "$root$2.new" && curl -sf -m 60 -T "$1" -Q "-SITE CHMOD 666 $2" -Q "-DELE $2.new" "$root$2"; }; then
    echo "STOP: $(basename "$2") was not sent. Close FruityStation on the PS5 (Options, Close Game), then run this again."; exit 1; fi
  # Some PS5 FTP servers unpack program files while sending them back; SELF switches that off.
  if [ "$(curl -sf -m 60 "$root$2" | sum)" = "$want" ] || [ "$(curl -sf -m 60 -Q SELF "$root$2" | sum)" = "$want" ]; then echo "sent and checked: $(basename "$2")"
  else echo "sent, but it could not be checked: $(basename "$2")"; fi
}
mkdir -p "$keep"
if [ $old = 1 ]; then
  [ -f "$keep/win32u.prx" ] || { echo "STOP: no old display module in $keep"; exit 1; }
  send "$keep/win32u.prx" "$app/$display"; echo "DONE. The old display module is back."; exit 0
fi
# The module that worked before, kept on the Mac before it is replaced: from the PS5, or from the package.
if [ ! -f "$keep/win32u.prx" ]; then
  for from in ps5 self mac; do
    case $from in ps5) curl -sf -m 60 -o "$keep/try" "$root$app/$display" ;; self) curl -sf -m 60 -Q SELF -o "$keep/try" "$root$app/$display" ;;
      mac) cp "$pack/homebrew/$title/$display" "$keep/try" 2>/dev/null ;; esac
    if [ -f "$keep/try" ] && [ "$(sum < "$keep/try")" = $first ]; then mv "$keep/try" "$keep/win32u.prx"; break; fi
  done
  rm -f "$keep/try"
  # A setup installed with 0.5.0 or later never had the old one: keep the module it has now.
  [ -f "$keep/win32u.prx" ] || curl -sf -m 60 -Q SELF -o "$keep/win32u.prx" "$root$app/$display" || curl -sf -m 60 -o "$keep/win32u.prx" "$root$app/$display"
  [ -s "$keep/win32u.prx" ] || { rm -f "$keep/win32u.prx"; echo "STOP: could not save a copy of the old display module, so nothing was changed."; exit 1; }
  echo "old display module saved in $keep"
fi
# Only the [input] part of the profile changes.
curl -sf -m 15 -o "$keep/profile.now" "$root$profile" && grep -q '^\[input\]' "$keep/profile.now" || { echo "STOP: could not read the controller settings on the PS5. Nothing was changed."; exit 1; }
[ -f "$keep/fl-studio.profile" ] || cp "$keep/profile.now" "$keep/fl-studio.profile"
{ sed '/^\[input\]/,$d' "$keep/profile.now"; sed -n '/^\[input\]/,$p' "$here/profiles/fl-studio.profile"; } > "$keep/profile.new"
for f in eboot.bin lapy.elf lapy-manifest.json; do send "$here/shell/$title/$f" "$app/$f"; done
send "$here/runtime/win32u.prx" "$app/$display"
send "$keep/profile.new" "$profile"
if [ -d "$pack/homebrew/$title" ]; then
  for f in eboot.bin lapy.elf lapy-manifest.json; do cp "$here/shell/$title/$f" "$pack/homebrew/$title/$f"; done
  cp "$here/runtime/win32u.prx" "$pack/homebrew/$title/$display"
  [ ! -f "$pack/fruitystation/profiles/fl-studio.profile" ] || cp "$keep/profile.new" "$pack/fruitystation/profiles/fl-studio.profile"
fi
rm -f "$keep/profile.now" "$keep/profile.new"
echo "DONE. Open FruityStation on the PS5."
