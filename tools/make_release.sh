#!/bin/bash
# For the project's owner, on the Mac: makes the release zip and a DRAFT release on GitHub. Nothing is public until
# you press Publish on GitHub, and people can only download it if the repository is public.
# usage: bash tools/make_release.sh [folder of your git clone, normally ~/FruityStation-GitHub]
set -euo pipefail
here=$(cd "$(dirname "$0")/.." && pwd); clone=${1:-"$HOME/FruityStation-GitHub"}; v=$(cat "$here/VERSION"); name="FruityStation-$v"
die() { echo "STOP: $*"; exit 1; }
[ -d "$clone/.git" ] || die "no git clone in $clone"
command -v gh > /dev/null || die "the GitHub command line program (gh) is missing"
repo=$(cd "$clone" && gh repo view --json nameWithOwner --jq .nameWithOwner) || die "gh could not read the repository. Run: gh auth login"
fix=$(ls -d "$HOME"/Downloads/fruitystation-crypt32* 2> /dev/null | while read -r d; do [ -f "$d/SHA256SUMS" ] && echo "$d"; done | tail -1)
[ -n "$fix" ] || die "the fruitystation-crypt32 folder from the GitHub build is not in Downloads"
(cd "$fix" && shasum -a 256 -c SHA256SUMS > /dev/null) || die "the crypt32 files do not match their checksums"
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
mkdir "$work/$name"; tar -C "$here" --exclude=.git --exclude=build --exclude=__pycache__ --exclude=.DS_Store --exclude=app/runtime/crypt32 -cf - . | tar -C "$work/$name" -xf -
page="https://github.com/$repo/releases/tag/v$v"
python3 - "$work/$name/docs/index.html" "$page" <<'PY'
import sys
p, url = sys.argv[1:]; s = open(p, encoding="utf-8").read()
s = s.replace('id="get" href="#install"', f'id="get" href="{url}"').replace("The beta isn't published yet. The download link will be here.", f'<a href="{url}">Get the zip from the Releases page</a>, not the source code download.')
open(p, "w", encoding="utf-8").write(s)
PY
bad=$(cd "$work/$name" && find . \( -iname '*.reg' -o -iname 'FL64*' -o -iname 'FLEngine*' -o -iname '*validation*' -o -iname '*.flp' -o -iname 'flstudio*' -o -iname 'session-*.log' \) | head -5)
[ -z "$bad" ] || die "these files must not be published: $bad"
# The repository gets the project; the zip also gets the built crypt32 module.
(cd "$clone" && git pull -q --ff-only && git ls-files -z | xargs -0 rm -f)
tar -C "$work/$name" -cf - . | tar -C "$clone" -xf -
(cd "$clone" && git add -A && { git diff --cached --quiet || git -c user.name="FruityStation" -c user.email="fruitystation@users.noreply.github.com" commit -qm "FruityStation $v"; } && git push -q)
mkdir -p "$work/$name/app/runtime/crypt32"; cp -R "$fix/x86_64-windows" "$fix/i386-windows" "$fix/SHA256SUMS" "$work/$name/app/runtime/crypt32/"
[ ! -f "$fix/COPYING.LIB" ] || cp "$fix/COPYING.LIB" "$work/$name/app/runtime/crypt32/"
out="$HOME/Desktop/$name.zip"; rm -f "$out"; (cd "$work" && zip -qr "$out" "$name"); sum=$(shasum -a 256 "$out" | cut -d' ' -f1)
{ echo "First public beta. It runs your own Windows FL Studio 2026 on a jailbroken PS5."; echo
  echo "**Download \`$name.zip\` below**, not the source code. Then on a Mac:"; echo; echo '```'
  echo "cd ~/Downloads; [ -d $name ] || unzip -q $name.zip; bash $name/install.sh"; echo '```'; echo
  echo "**No license yet?** The free trial works: all features, but it can't reopen a saved project."; echo
  echo "**Have a license?** Sign in to your Image-Line account inside FL Studio on the PS5: Help > Unlock FL Studio > Unlock with account. No license files are needed."; echo
  echo "**Official copies only.** Get the Windows installer from image-line.com. Cracked copies are not supported."; echo
  echo "Confirmed on one console so far (Digital Edition, firmware 14.23). The README lists what works, what is untested and what doesn't work yet."; echo
  echo "Contains no FL Studio files. Unofficial, not affiliated with Sony or Image-Line."; echo; echo "SHA-256: \`$sum\`"; } > "$work/notes.md"
cd "$clone"
if gh release view "v$v" > /dev/null 2>&1; then gh release upload "v$v" "$out" --clobber; else gh release create "v$v" "$out" --draft --prerelease --title "FruityStation $v" --notes-file "$work/notes.md"; fi
echo; echo "DRAFT READY: https://github.com/$repo/releases"; echo "Zip on your Desktop: $name.zip"
echo "The repository is: $(gh repo view --json visibility --jq .visibility)"
