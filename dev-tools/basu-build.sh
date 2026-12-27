#!/bin/sh
# Builds the basu darwin branch with meson inside the queue. Usage: maclock sh basu-build.sh SRC BUILDDIR
set -eu
SRC=$1
B=$2
exec nix-shell -p meson ninja pkg-config gperf python3 --add-root "$QD_GCROOTS/basu-shell" --indirect --run "cd '$SRC' && meson setup --reconfigure '$B' -Dlibcap=disabled -Daudit=disabled -Ddefault_library=static && meson compile -C '$B' -k 0"
