#!/bin/bash
# For the project's owner, on the Mac: makes the release, looks through the repository's whole history for things
# that must stay private, asks once, then makes the repository, the release and the showcase page public.
# usage: bash tools/publish.sh [folder of your git clone, normally ~/FruityStation-GitHub]
set -euo pipefail
here=$(cd "$(dirname "$0")/.." && pwd); clone=${1:-"$HOME/FruityStation-GitHub"}; v=$(cat "$here/VERSION")
die() { echo "STOP: $*"; echo "Nothing was made public by this run."; exit 1; }
echo "FruityStation $v. The repository is public, so its files and README change as soon as this goes on. The release itself stays a draft until you say so."
printf 'Press Return to go on, or Control-C to stop: '; read -r _
bash "$here/tools/make_release.sh" "$clone" || die "the draft could not be made (see above)"
cd "$clone"; repo=$(gh repo view --json nameWithOwner --jq .nameWithOwner); branch=$(git branch --show-current)
git fetch -q --tags origin
echo; echo "Checking every old version in the repository..."
names=$(git log --all --format= --name-only | sort -u | grep -iE '\.(reg|flp|exe|zip|log|mov|mp4|pem|key|env)$|FLRegkey|validation|FL64|FLEngine|flstudio' | grep -vE '^docs/media/(eq|wheel)\.mp4$|^(app|runtime)/versions\.env$|^(setup/setup|import/fruitystation-setup|probe/fruitystation-probe|radial/fruitystation-radial|asio/asio)\.exe$' || true)
[ -z "$names" ] || die "these files are in the history and need a look first:"$'\n'"$names"
words=$(git log --all --oneline -i -G"/Users/$(id -un)|BEGIN [A-Z ]*PRIVATE KEY|gh[pousr]_[A-Za-z0-9]{30}|github_pat_[A-Za-z0-9_]{20}" | head -5)
[ -z "$words" ] || die "your Mac user name or a key is in these versions:"$'\n'"$words"
echo "No FL Studio, license, project or key files found."
echo; echo "These names and emails are attached to your commits, and everyone will be able to see them:"
git log --all --format='  %an <%ae>%n  %cn <%ce>' | sort -u
echo; echo "This makes public: github.com/$repo with its whole history, its build logs, and release v$v."
echo "People can copy it straight away, so it can't really be taken back."
printf 'Type publish to go ahead, or press Return to stop: '; read -r answer
[ "$answer" = publish ] || die "you chose to stop. The draft is still there."
[ "$(gh repo view --json visibility --jq .visibility)" = PUBLIC ] || gh api -X PATCH "repos/$repo" -F private=false > /dev/null || die "GitHub refused to make the repository public"
echo "The repository is public."
gh release edit "v$v" --draft=false --prerelease > /dev/null || { echo "STOP: the repository is public, but the release is still a draft. Press Publish at https://github.com/$repo/releases"; exit 1; }
echo "Release: https://github.com/$repo/releases/tag/v$v"
if gh api "repos/$repo/pages" > /dev/null 2>&1 || gh api -X POST "repos/$repo/pages" -f "source[branch]=$branch" -f "source[path]=/docs" > /dev/null 2>&1; then
  site=$(gh api "repos/$repo/pages" --jq .html_url); gh repo edit --homepage "$site" --description "Run your own Windows FL Studio on a jailbroken PS5. Unofficial beta." > /dev/null 2>&1 || true
  echo "Showcase page: $site (ready in a few minutes)"
else echo "The showcase page did not switch on. On GitHub: Settings > Pages > branch $branch, folder /docs."; fi
echo "DONE. FruityStation $v is out."
echo "Next, ProsperoStore:  bash $here/tools/submit_store.sh"
