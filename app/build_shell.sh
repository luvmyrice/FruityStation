#!/bin/bash
# Rebuilds app/shell from source on Linux. Mac users do not need this.
# usage: build_shell.sh <prospero-win checkout> <ps5-native-app-boilerplate, built> <lapy helper output folder>
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); . "$here/versions.env"
src=$(cd "$1" && pwd); foundation=$(cd "$2" && pwd); helper=$(cd "$3" && pwd)
[ "$(git -C "$src" rev-parse HEAD)" = "$PROSPERO_REV" ] || { echo "prospero-win must be at $PROSPERO_REV"; exit 1; }
git -C "$src" apply --reverse --check "$here/fixed-profile.patch" 2>/dev/null || git -C "$src" apply "$here/fixed-profile.patch"
cd "$src"
PS5_NATIVE_FOUNDATION=$foundation PW_FOUNDATION_READY=1 PW_TITLE_ID=FAKE20260 PW_TITLE_NAME=FruityStation \
  PW_TITLE_ICON=$here/icon0.png PW_DATA_ROOT=/data/fruitystation PW_FIXED_PROFILE=fl-studio \
  PW_LAPY_HELPER_ELF=$helper/lapy.elf PW_LAPY_HELPER_MANIFEST=$helper/lapy-manifest.json bash tools/build_native.sh
rm -rf "$here/shell/FAKE20260"; mkdir -p "$here/shell"; cp -R dist/FAKE20260 "$here/shell/"
python3 "$here/set_version.py"
