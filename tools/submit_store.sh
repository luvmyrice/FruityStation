#!/bin/bash
# For the project's owner, on the Mac: proposes the published release to ProsperoStore's catalog, as a pull request from
# your GitHub account. A maintainer reviews it. Shows everything and asks before anything is sent.
# usage: bash tools/submit_store.sh
set -euo pipefail
here=$(cd "$(dirname "$0")/.." && pwd); v=$(cat "$here/VERSION"); id=FAKE20260; repo=luvmyrice/FruityStation; catalog=darkxex/ps5-homebrew-catalog
die() { echo "STOP: $*"; echo "Nothing was sent."; exit 1; }
command -v gh > /dev/null || die "the GitHub command line program (gh) is missing"
login=$(gh api user --jq .login) || die "sign in first: gh auth login"
[ "$login" = "${repo%%/*}" ] || die "you are signed in as $login. The store wants the request from ${repo%%/*}."
info=$(gh api "repos/$repo/releases/tags/v$v") || die "v$v is not published yet. Run tools/publish.sh first."
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
printf '%s' "$info" > "$work/release.json"
python3 - "$work" "$v" "$repo" "$id" <<'PY' || die "the release is not ready for the store"
import json, pathlib, sys
work, v, repo, tid = pathlib.Path(sys.argv[1]), *sys.argv[2:]
r = json.loads((work / "release.json").read_text()); a = [x for x in r["assets"] if x["name"] == tid + ".zip"]
if r["draft"] or len(a) != 1 or not str(a[0].get("digest")).startswith("sha256:"): sys.exit(f"{tid}.zip or its checksum is missing in the release")
raw = f"https://raw.githubusercontent.com/{repo}/v{v}/app/icon0.png"
record = {"titleid": tid, "name": "FruityStation", "kind": "app", "category": "music",
  "description": "Runs the official Windows version of FL Studio 2026: free trial or your own license. Guided setup and controller wheels. Unofficial, not affiliated with Image-Line or Sony.",
  "license": "GPL-3.0", "author": "luvmyrice", "version": v, "source_repo": f"https://github.com/{repo}",
  "artifact_url": f"https://github.com/{repo}/releases/download/v{v}/{tid}.zip", "sha256": a[0]["digest"][7:], "icon_url": raw, "internalOnly": True}
assert len(record["description"]) <= 200
(work / "record.json").write_text(json.dumps(record, indent=2) + "\n")
(work / "body.md").write_text(f"""**Title ID:** {tid}
**New listing, update or reservation:** new
**What the app does:** Runs the official Windows version of FL Studio 2026 on the PS5 through Wine (prospero-win and the Playden kit). On the first start it downloads the installer from Image-Line's own server, or takes it from a USB stick, and only accepts Image-Line's signed file. It contains no FL Studio files. The free trial works; a license is activated inside FL Studio.
**Category:** music
**Fork or derivative of an app in the catalog?** It uses the runtime of Playden (credited), for a different purpose: one app, FL Studio, with its own setup, controller wheels, menu, text keyboard and display changes.
**Is `source_repo` yours?** yes

Tested on one console so far: Digital Edition, firmware 14.23.
""")
PY
echo "This is the listing:"; echo; cat "$work/record.json"; echo; echo "And the message to the reviewers:"; echo; cat "$work/body.md"
if gh api "repos/$catalog/contents/apps/$id.json" --jq .html_url > "$work/listed" 2> /dev/null; then die "$id is already listed: $(cat "$work/listed"). The store finds new releases by itself every day."; fi
printf 'Type submit to send it, or press Return to stop: '; read -r answer; [ "$answer" = submit ] || die "you chose to stop"
fork="$login/${catalog##*/}"; base=$(gh api "repos/$catalog" --jq .default_branch); branch="fruitystation-$v"
gh api "repos/$fork" > /dev/null 2>&1 || { gh repo fork "$catalog" --clone=false > /dev/null; sleep 8; }
gh repo sync "$fork" --branch "$base" > /dev/null || die "your copy of the catalog could not be updated"
tip=$(gh api "repos/$fork/git/ref/heads/$base" --jq .object.sha)
gh api "repos/$fork/git/refs" -f "ref=refs/heads/$branch" -f "sha=$tip" > /dev/null || die "the branch $branch is already there. Look at https://github.com/$catalog/pulls first."
gh api -X PUT "repos/$fork/contents/apps/$id.json" -f "message=Add FruityStation $v" -f "branch=$branch" -f "content=$(base64 < "$work/record.json" | tr -d '\n')" > /dev/null
gh pr create --repo "$catalog" --base "$base" --head "$login:$branch" --title "Add FruityStation ($id)" --body-file "$work/body.md"
echo "SENT. The store's checks run by themselves, then a maintainer looks at it. Replies come to your GitHub account."
