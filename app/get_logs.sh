#!/bin/bash
# Copies FruityStation's logs from the PS5 into one folder and one zip on the Desktop. Changes nothing on the PS5.
# usage: get_logs.sh <PS5 address> [FTP port]
set -u
ip=${1:-}; port=${2:-2121}; [ -n "$ip" ] || { echo "usage: bash $0 <PS5 address>"; exit 1; }
ftp="ftp://$ip:$port/data/fruitystation"; out="$HOME/Desktop/FruityStation-PS5-Logs/$(date +%Y-%m-%d-%H%M%S)"; mkdir -p "$out"
curl -sf -m 15 "$ftp/" > /dev/null || { echo "STOP: could not open /data/fruitystation on $ip. Is FTP running on the PS5?"; exit 1; }
for f in $(curl -s -m 15 "$ftp/logs/" | tr -d '\r' | awk '{print $NF}' | grep -E '\.(log|txt)$'); do curl -s -m 60 -o "$out/$f" "$ftp/logs/$f"; done
curl -sf -m 60 -o "$out/fruitystation-probe.log" "$ftp/prefixes/fl-studio/drive_c/FruityStation/fruitystation-probe.log" || echo "no log from the test app"
curl -sf -m 60 -o "$out/setup.log" "$ftp/prefixes/fl-studio/drive_c/FruityStation/setup.log" || curl -sf -m 60 -o "$out/setup.log" "$ftp/prefixes/setup-test/drive_c/FruityStation/setup.log" || true
{ echo "== profiles"; curl -s -m 15 "$ftp/profiles/"; echo "== prefixes"; curl -s -m 15 "$ftp/prefixes/"; echo "== fl-studio"; curl -s -m 15 "$ftp/prefixes/fl-studio/"; grep "^name" <(curl -s -m 15 "$ftp/profiles/fl-studio.profile"); } > "$out/folders.txt" 2>&1
newest=$(ls "$out" | grep -E '^session-[0-9]+\.log$' | sort -t- -k2 -n | tail -1)
[ -z "$newest" ] || { echo "---- end of $newest ----"; tail -15 "$out/$newest"; }
[ ! -f "$out/setup.log" ] || { echo "---- setup screen ----"; tr -d '\r' < "$out/setup.log"; }
[ ! -f "$out/fruitystation-probe.log" ] || { echo "---- test app ----"; tr -d '\r' < "$out/fruitystation-probe.log" | grep -v "^INPUT wheel"; }
(cd "$out/.." && zip -qr "$(basename "$out").zip" "$(basename "$out")"); echo "ZIP: $out.zip"
