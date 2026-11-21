#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
build=$(mktemp -d /tmp/gav-original-sound.XXXXXX)
trap 'rm -rf "$build"' EXIT HUP INT TERM
${CXX:-g++} -std=c++11 -Wall -Wextra -I"$root" "$root/tests/original_sound.cpp" \
  "$root/OriginalSound.cpp" -o "$build/original-sound"
"$build/original-sound"
printf 'Original sound playback checks passed\n'
