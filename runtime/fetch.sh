#!/bin/sh
# Fetches the pinned sources into build/ and adds the FruityStation patch.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
. "$root/runtime/versions.env"
get() { # url rev dir
  mkdir -p "$3"; git -C "$3" init -q
  git -C "$3" fetch -q --depth 1 "$1" "$2"
  git -C "$3" checkout -q -B pinned FETCH_HEAD
  [ "$(git -C "$3" rev-parse HEAD)" = "$2" ] || { echo "wrong revision in $3" >&2; exit 1; }
}
rm -rf "$root/build/prospero-win"
get "$PROSPERO_URL" "$PROSPERO_REV" "$root/build/prospero-win"
[ -d "$root/build/wine/.git" ] || get "$WINE_URL" "$WINE_REV" "$root/build/wine"
pin=$(sed -n 's/^WINE_COMMIT=//p' "$root/build/prospero-win/tools/build_wine_ps5.sh")
[ "$pin" = "$WINE_REV" ] || { echo "prospero-win now pins Wine $pin" >&2; exit 1; }
git -C "$root/build/prospero-win" apply --index "$root/runtime/prospero-win-crypt32.patch"
echo "sources ready"
