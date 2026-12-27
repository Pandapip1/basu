#!/bin/sh
# Builds the basu darwin branch with meson inside the queue. Usage: maclock sh dev-tools/basu-build.sh SRC BUILDDIR
set -eu
SRC=$1
B=$2
nix build --out-link "$QD_GCROOTS/tools" nixpkgs#meson nixpkgs#ninja nixpkgs#pkg-config nixpkgs#gperf nixpkgs#python3
P=
for l in "$QD_GCROOTS"/tools*; do P="$l/bin:$P"; done
PATH="$P$PATH"
cd "$SRC"
meson setup --reconfigure "$B" -Dlibcap=disabled -Daudit=disabled -Ddefault_library=static
meson compile -C "$B" -k 0

meson test -C "$B" test-bus-peer
