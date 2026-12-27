#!/bin/sh
# Builds every commit from the test commit to HEAD in its own worktree and runs test-bus-peer on it.
# Usage: maclock sh dev-tools/basu-each-commit.sh SRC FIRST   (FIRST = the test commit)
set -u
SRC=$1
FIRST=$2
nix build --out-link "$QD_GCROOTS/tools" nixpkgs#meson nixpkgs#ninja nixpkgs#pkg-config nixpkgs#gperf nixpkgs#python3 || exit 1
P=
for l in "$QD_GCROOTS"/tools*; do P="$l/bin:$P"; done
PATH="$P$PATH"
cd "$SRC"
W="$SRC/build/each"
rm -rf "$W"
for c in $(git rev-list --reverse "$FIRST^..HEAD"); do
        git worktree add --detach "$W" "$c" >/dev/null 2>&1 || exit 1
        (cd "$W" && meson setup b -Dlibcap=disabled -Daudit=disabled -Ddefault_library=static >setup.log 2>&1 && meson compile -C b >compile.log 2>&1 && meson test -C b test-bus-peer >test.log 2>&1)
        rc=$?
        echo "$(git log -1 --format='%h %s' "$c") rc=$rc"
        [ $rc -ne 0 ] && { tail -n 5 "$W/setup.log" "$W/compile.log" "$W/test.log" 2>/dev/null | cut -c1-200; }
        git worktree remove --force "$W"
done
