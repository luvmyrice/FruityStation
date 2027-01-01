#!/bin/bash
# For the project's owner, on the Mac: puts the project on GitHub, builds the PS5 app as FAKE20260.zip, and makes a
# DRAFT release with it. The release is not public until tools/publish.sh or you publish it; the project's files are.
# usage: bash tools/make_release.sh [folder of your git clone, normally ~/FruityStation-GitHub]
set -euo pipefail
here=$(cd "$(dirname "$0")/.." && pwd); clone=${1:-"$HOME/FruityStation-GitHub"}; v=$(cat "$here/VERSION"); name="FruityStation-$v"
die() { echo "STOP: $*"; exit 1; }
[ -d "$clone/.git" ] || die "no git clone in $clone"
command -v gh > /dev/null || die "the GitHub command line program (gh) is missing"
repo=$(cd "$clone" && gh repo view --json nameWithOwner --jq .nameWithOwner) || die "gh could not read the repository. Run: gh auth login"
fix="$here/app/runtime/crypt32"   # a package from Claude or a release holds it; else the download from the GitHub build
[ -f "$fix/SHA256SUMS" ] || fix=$(ls -d "$HOME"/Downloads/fruitystation-crypt32* 2> /dev/null | while read -r d; do [ -f "$d/SHA256SUMS" ] && echo "$d"; done | tail -1)
[ -n "$fix" ] || die "the fruitystation-crypt32 folder from the GitHub build is not in Downloads"
(cd "$fix" && shasum -a 256 -c SHA256SUMS > /dev/null) || die "the crypt32 files do not match their checksums"
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
mkdir "$work/$name"; tar -C "$here" --exclude=.git --exclude=build --exclude=__pycache__ --exclude=.DS_Store --exclude=app/runtime/crypt32 -cf - . | tar -C "$work/$name" -xf -
bad=$(cd "$work/$name" && find . \( -iname '*.reg' -o -iname 'FL64*' -o -iname 'FLEngine*' -o -iname '*validation*' -o -iname '*.flp' -o -iname 'flstudio*' -o -iname 'session-*.log' \) | head -5)
[ -z "$bad" ] || die "these files must not be published: $bad"
# The repository gets the project; the zip also gets the built crypt32 module.
(cd "$clone" && git pull -q --ff-only && git ls-files -z | xargs -0 rm -f)
tar -C "$work/$name" -cf - . | tar -C "$clone" -xf -
(cd "$clone" && git add -A && { git diff --cached --quiet || git -c user.name="FruityStation" -c user.email="fruitystation@users.noreply.github.com" commit -qm "FruityStation $v"; } && git push -q)
echo; echo "Building the PS5 app (about 1 GB, a few minutes)"
out="$HOME/Desktop/FruityStation-$v-store"; mkdir -p "$out"; zip="$out/FAKE20260.zip"
python3 "$here/app/make_app.py" --store --replace --crypt32 "$fix" --out "$HOME/Desktop/FruityStation-Store" --zip "$zip" || die "the app could not be built"
sum=$(shasum -a 256 "$zip" | cut -d' ' -f1); { cat "$here/docs/release-notes.md"; echo; echo "SHA-256: \`$sum\`"; } > "$work/notes.md"
cd "$clone"
echo "Sending it to GitHub as a draft"
if gh release view "v$v" > /dev/null 2>&1; then
  [ "$(gh release view "v$v" --json isDraft --jq .isDraft)" = true ] || die "v$v is already public. The store pins that exact file, so it is never replaced: raise VERSION instead."
  gh release upload "v$v" "$zip" --clobber; gh release edit "v$v" --notes-file "$work/notes.md" > /dev/null
else gh release create "v$v" "$zip" --draft --prerelease --title "FruityStation $v" --notes-file "$work/notes.md"; fi
echo; echo "DRAFT READY: https://github.com/$repo/releases"; echo "The file: $zip"
echo "The repository is: $(gh repo view --json visibility --jq .visibility)"
